// The file name is made up (the original's isn't known).
// The mini-game select screen's module: a carousel of mini-game thumbnails with a magnifier over
// the middle one, its description and high score; in a tournament, picking five games onto clapper
// boards, or having the talent scout pick them at random. The names are made up; unknown things
// keep their address names.
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <extras.h>

#include "engine/macros.h"
#include "engine/camera/Camera.h"
#include "game/rendering/Viewport.h"
#include "game/ui/SBHUDisplayModule.h"
#include "game/menus/SBLevelSelectModule.h"
#include "game/menus/SBCharSelectModule.h"
#include "game/rendering/PrimitivePasses.h"
#include "game/ui/widgets/TextWidget.h"
#include "game/ui/widgets/TextureWidget.h"
#include "game/ui/widgets/SpinnerWidget.h"
#include "game/ui/widgets/MenuTreeWidget.h"
#include "game/ui/OverlayLayout.h"
#include "game/system/SBGameGroup.h"
#include "game/system/SBGame.h"
#include "game/system/GameMain.h"
#include "game/system/SBLevel.h"
#include "game/system/SBZone.h"
#include "game/ui/widgets/WidgetScaleEffect.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Input.h"
#include "game/system/CallScriptFunction.h"
#include "game/UnlockIds.h"
#if ALPHABETICAL_MINIGAMES
#include "engine/text/StringTable.h"
#endif
#if QUICK_MENU_SCROLLING
#include "game/menus/QuickMenuScrolling.h"
#endif

void DrawLoadingFrame();
extern unsigned char g_isGroupFinished;

// The game confirmed, played once the confirmation is over
int g_pickedGame;

// The games that show a hint while locked
const char* g_bronzeGame = "mg_0003";
const char* g_bronzeHintTextId = "999-532";
const char* g_silverGame = "mg_0097";
const char* g_silverHintTextId = "999-533";
const char* g_goldGame = "mg_0008";
const char* g_secondGoldGame = "mg_0046";
const char* g_goldHintTextId = "999-534";
const char* g_selectionHeadingTextId = "1000-318";
const char* g_selectionLayoutName = "GameSelection";
// Nothing uses s_gameType, s_numberOfGames or s_singleGroup
static const char* const s_gameType = "GameType";
const char* g_paragraphFont = "sbParagraph.fon";
const char* g_headingsFont = "sbHeadings.fon";
const char* g_thumbnailMenuName = "ThumbnailMenu";
const char* g_titleSpinnerName = "TitleSpinner";
const char* g_blurbName = "GameBlurb";
const char* g_focusedBorderName = "FocusedBorder";
static const char* const s_numberOfGames = "NumberOfGames";
const char* g_frameTexture = "tx8_hud_beltframe";
const char* g_buckleTexture = "tx1_hud_buckle";
const char* g_lockedTexture = "tx8_hud_locked";
const char* g_goldFillTexture = "tx8_hud_goldfill_alpha";
const char* g_blackSquareTexture = "tex_black_square";
const char* g_lockedTitleTextId = "999-530";
const char* g_lockedBlurbTextId = "999-531";
const char* g_tooManyPlayersTextId = "999-599";
const char* g_fewPlayersGame = "mg_0098";
const char* g_startPromptTextId = "1000-60";
const char* g_highScoreTextId = "1000-61";
const char* g_scoutPromptTextId = "1000-62";
const char* g_changeGameSound = "lss_changegame";
const char* g_clapperCloseSound = "lss_clapper_close";
const char* g_clapperTexture = "tx8_hud_clapper_all";
const char* g_clapperBackTexture = "tex_black_square";
const char* g_tournamentGroupName = "TournamentGroup";
static const char* const s_singleGroup = "SingleGroup";
const char* g_storyPromptTextId = "1000-63";

// The halves of the clapper boards' texture: shut and open
static const float s_clapperShutUv[2] = {0.0f, 0.25f};
static const float s_clapperOpenUv[2] = {0.25f, 0.5f};

// Whether a game is unlocked
static inline bool IsGameUnlocked(int a_game)
{
    Unlocks& unlocks = g_gameData->m_unlocks;
    return unlocks.IsValidGame(a_game) ? unlocks.m_games[a_game].m_unlocked : false;
}

// The screen being shown
static inline ModuleList* GetShownScreen()
{
    return GetScreen(g_activeScreen);
}

// The character select's module of a screen (NULL if there's none)
static inline SBCharSelectModule* GetCharSelect(ModuleList* a_screen)
{
    return static_cast<SBCharSelectModule*>(a_screen->GetModule("CharSelectModule"));
}

// The HUD's overlay (its heading and prompts)
static inline OverlayLayout* GetOverlay()
{
    return GetHUD()->m_overlay;
}

// The index of a game in the list (-1 if it isn't there)
static inline int IndexOfGame(const Array<int>& a_games, int a_game)
{
    for (int i = 0; (unsigned int)i < a_games.m_size; i++) {
        if (a_games.m_data[i] == a_game) {
            return i;
        }
    }
    return -1;
}

// 0x8026FD28
SBLevelSelectModule::SBLevelSelectModule()
{
    unkE8 = "";
    m_savedOverlayStyle = 0;
    m_nextAction = NEXT_NONE;
    m_state = STATE_LEAVE;
    m_isEnabled = false;
    m_isShown = false;
    m_isStarted = false;
    m_hud = 0;
    unk124 = true;
    m_savedPadLock = -1;
    m_confirmTimer = 0.0f;
    m_stepTimer = 0.0f;
    m_stateTimer = 0.0f;
    m_spinDuration = 0.0f;
    m_takesInput = true;
    m_cameraHandle.m_value = 0;
    m_isCameraMoved = false;
    m_previousCamera = 0;
    m_isSpinningBack = true;
    m_randomTurns = 0;
    m_turnCount = 0;
    m_hasFewEnoughPlayers = true;
    m_choosingPad = -1;
    m_arePadsLocked = false;
}

// 0x8026FF58
SBLevelSelectModule::~SBLevelSelectModule()
{
    if (m_isStarted) {
        Stop();
    }
}

// 0x80270080
bool SBLevelSelectModule::Start()
{
    m_menu.m_layout = m_hud->AddLayout(String(g_selectionLayoutName), String::EmptyString());
    if (m_menu.m_layout == 0) {
        return false;
    }
    m_menu.m_layout->m_enterTransition = 1;
    m_menu.m_layout->m_exitTransition = 2;
    m_menu.m_layout->m_justify = JT_MIDDLE_CENTER;
    LoadResources();
    m_menu.m_layout->m_visible = false;
    m_menu.m_layout->Init();
    m_isStarted = true;
    return true;
}

// 0x80270148
bool SBLevelSelectModule::Update(float a_dt)
{
    if (!m_isStarted) {
        return false;
    }
    if (UpdateTimedStates(a_dt)) {
        return true;
    }
    DisplayLayout* shown = m_hud->m_activeLayout;
    if (shown == 0 || (shown != 0 && shown->m_name.GetHeader()->m_length != 0 &&
                       stricmp(shown->m_name.m_chars, g_selectionLayoutName) != 0)) {
        return true;
    }
    if (IsInputHeld() && (GetState() >= NUM_STATES || GetState() < STATE_SCOUT_PICK)) {
        return true;
    }
    if (m_isShown && GetNextAction() == NEXT_IDLE && m_menu.m_layout->m_state == 0) {
        m_savedPadLock = g_menuNav.m_inputLock;
        g_menuNav.m_inputLock = PAD_LOCK;
        if (g_menuNav.IsPressed(MENU_START)) {
            if (g_gameData->m_profileType == 1 && m_menu.m_pickedGames.m_size != 0) {
                PlayUISound("ui_accept");
                SetState(STATE_START_TOURNAMENT);
            }
        } else if (g_menuNav.IsPressed(MENU_SCOUT)) {
            if (g_gameData->m_profileType != 0) {
                PlayUISound("ui_accept");
                SetState(STATE_SCOUT_START);
            }
        } else if (m_takesInput && (g_menuNav.IsPressed(MENU_LEFT) || g_menuNav.IsPressed(MENU_RIGHT))) {
            if (GetState() == STATE_BROWSE) {
                if (g_menuNav.IsPressed(MENU_LEFT)) {
                    TurnBack(a_dt);
                } else if (g_menuNav.IsPressed(MENU_RIGHT)) {
                    TurnForward(a_dt);
                }
            }
        } else if (m_takesInput && g_menuNav.IsPressed(MENU_SELECT)) {
            if (GetState() == STATE_BROWSE) {
                m_menu.m_tree->Confirm();
            }
        } else if (g_menuNav.IsPressed(MENU_BACK)) {
            if (g_gameData->m_profileType == 2) {
                SetState(STATE_LEAVE);
            } else if (g_gameData->m_profileType == 1) {
                PlayUISound("ui_cancel");
                if (m_menu.m_pickedGames.m_size != 0) {
                    UnpickGame();
                } else {
                    SetState(STATE_LEAVE);
                }
            } else if (g_gameData->m_profileType == 0) {
                SetState(STATE_LEAVE);
            }
        }
        g_menuNav.m_inputLock = m_savedPadLock;
        m_savedPadLock = -1;
    }
    return true;
}

// 0x802704D4
bool SBLevelSelectModule::Draw(float a_dt)
{
    return true;
}

// 0x802704DC
bool SBLevelSelectModule::Stop()
{
    m_games.Clear();
    DeleteWidgets();
    m_menu.m_layout = 0;
    m_hud = 0;
    if (m_savedPadLock != -1) {
        g_menuNav.m_inputLock = m_savedPadLock;
        m_savedPadLock = -1;
    }
    if (m_arePadsLocked) {
        LockOtherPads(false);
    }
    m_isStarted = false;
    return true;
}

// 0x80270580
// Moves its screen to the new HUD if it had one
void SBLevelSelectModule::ShowLevelSelectModule(SBHUDisplayModule* a_hud)
{
    if (m_hud != 0) {
        if (a_hud != m_menu.m_layout->m_displayModule) {
            m_menu.m_layout->m_displayModule->MoveLayout(m_menu.m_layout->m_name, a_hud);
            m_hud = reinterpret_cast<SBHUDisplayModule*>(m_menu.m_layout->m_displayModule);
        }
    } else {
        m_hud = a_hud;
    }
}

// 0x802705E4
void SBLevelSelectModule::UnpickGame()
{
    int board = m_menu.m_pickedGames.m_size - 1;
    m_menu.m_clapperBoards[board].m_game = 0;
    m_menu.m_clapperBoards[board].m_image->SetVisible(false);
    m_menu.m_clapperBoards[board].m_board->SetTextureU(s_clapperOpenUv[0], s_clapperOpenUv[1], 0.0f, 3);
    m_menu.m_pickedGames.m_size--;
    if (m_menu.m_pickedGames.m_size < ARRAY_SIZE(m_menu.m_clapperBoards) && GetState() == STATE_BROWSE) {
        GetHUD()->m_overlay->SetOverlayStyle(OT_BROWSE_BACK_ACCEPT);
        m_takesInput = true;
    }
    m_menu.m_startPrompt->StopFlash(true);
    UpdateStartPrompt();
}

// 0x802706B4
void SBLevelSelectModule::OnSetUpdateEnabled(bool a_isEnabled)
{
    if (m_menu.m_layout != 0 && m_isStarted) {
        m_nextAction = NEXT_BUSY;
        if (a_isEnabled && !m_isEnabled) {
            m_isEnabled = true;
        } else if (m_isEnabled) {
            m_isEnabled = false;
        }
        m_nextAction = NEXT_IDLE;
    }
}

// 0x80270714
void SBLevelSelectModule::OnSetDrawEnabled(bool a_show)
{
    m_nextAction = NEXT_BUSY;
    if (a_show) {
        BuildGameList();
        CreateWidgets();
        if (g_gameData->m_profileType == 0 && (int)m_games.m_size <= 3) {
            m_menu.m_middleGame = 3 - m_games.m_size;
        } else {
            m_menu.m_middleGame = 3;
        }
        m_menu.m_titleSpinner->SetSpinnerIndex(m_menu.m_middleGame, true);
        m_menu.m_pickedGames.Clear();
        SetState(STATE_BROWSE);
        m_hud->SetActiveLayout(m_menu.m_layout->m_name);
        m_menu.m_layout->m_visible = true;
        if (g_gameData->m_profileType == 1) {
            ShowClapperBoards(true);
        } else {
            ShowClapperBoards(false);
        }
        SBHUDisplayModule* hud = GetHUD();
        m_savedOverlayStyle = hud->m_overlay->m_overlayStyle;
        hud->m_overlay->SetOverlayStyle(OT_BROWSE_BACK_ACCEPT);
        TextWidget* heading = hud->m_overlay->m_headingText;
        if (heading != 0) {
            heading->SetTextId(String(g_selectionHeadingTextId));
            hud->m_overlay->SetHeadingVisible(true, 0.0f);
        }
        if (g_gameData->m_profileType != 0) {
            ModuleList* screen = GetShownScreen();
            if (screen != 0) {
                SBCharSelectModule* module = GetCharSelect(screen);
                if (module != 0) {
                    m_choosingPad = module->m_chooser;
                }
            }
        }
        LockOtherPads(true);
        m_isShown = true;
    } else if (m_isShown) {
        DeleteWidgets();
        m_games.Clear();
        SetState(STATE_LEAVE);
        m_menu.m_layout->m_visible = false;
        GetOverlay()->SetOverlayStyle(m_savedOverlayStyle);
        m_isShown = false;
        LockOtherPads(false);
    }
    m_nextAction = NEXT_IDLE;
}

// 0x8027096C
// Entering a thumbnail: its border goes
static void OnThumbnailFocus(void* a_data)
{
    LevelThumbnail* item = static_cast<LevelThumbnail*>(a_data);
    item->m_border->SetVisible(false);
}

// 0x802709A0
// Leaving a thumbnail: back to normal size, with its border
static void OnThumbnailLoseFocus(void* a_data)
{
    LevelThumbnail* item = static_cast<LevelThumbnail*>(a_data);
    item->m_picture->SetScale(1.0f, 1.0f, 0.0f, 3);
    item->m_padlock->SetScale(1.0f, 1.0f, 0.0f, 3);
    item->m_border->SetVisible(true);
}

// Puts the game on the next clapper board and shuts it. Only inlined.
inline void SBLevelSelectModule::PickGame(MiniGameInfo* a_game)
{
    PlayUISound("ui_accept");
    m_menu.m_pickedGames.Add(a_game->m_id);
    int board = m_menu.m_pickedGames.m_size - 1;
    MiniGameInfo* data = GetMiniGame(GetMiniGameIndex(a_game->m_id));
    m_menu.m_clapperBoards[board].m_game = data;
    m_menu.m_clapperBoards[board].m_image->SetTexture(String(data->m_hudTexture));
    m_menu.m_clapperBoards[board].m_image->SetScale(1.0f, 1.0f, 0.0f, 3);
    m_menu.m_clapperBoards[board].m_image->SetWobble(0.5f, 1.0f, 0.2f, 0.0f);
    m_menu.m_clapperBoards[board].m_image->StopWobble(0.5f);
    m_menu.m_clapperBoards[board].m_image->SetVisible(true);
    m_menu.m_clapperBoards[board].m_board->SetTextureU(s_clapperShutUv[0], s_clapperShutUv[1], 0.0f, 3);
    PlaySound(g_clapperCloseSound, 0.0f, false, false);
    if (m_menu.m_pickedGames.m_size == ARRAY_SIZE(m_menu.m_clapperBoards)) {
        m_menu.m_startPrompt->SetFlash(0.5f);
        if (GetState() == STATE_BROWSE) {
            GetOverlay()->SetOverlayStyle(OT_BACK);
            m_takesInput = false;
        }
    }
    UpdateStartPrompt();
}

// 0x80270A10
// Confirming a thumbnail: picks its game
static void OnThumbnailConfirm(void* a_data)
{
    LevelThumbnail* item = static_cast<LevelThumbnail*>(a_data);
    ModuleList* screen = GetShownScreen();
    if (screen == 0) {
        return;
    }
    SBLevelSelectModule* module =
        static_cast<SBLevelSelectModule*>(screen->GetModule("LevelSelectModule"));
    if (module == 0) {
        return;
    }
    int game = GetMiniGameIndex(item->m_game->m_id);
    if (!IsGameUnlocked(game)) {
        return;
    }
    if (stricmp(item->m_game->m_id, g_fewPlayersGame) != 0 ||
        (stricmp(item->m_game->m_id, g_fewPlayersGame) == 0 && module->m_hasFewEnoughPlayers)) {
        if (g_gameData->m_profileType == 1) {
            MiniGameInfo* data = item->m_game;
            if ((int)module->m_menu.m_pickedGames.m_size <
                ARRAY_SIZE(module->m_menu.m_clapperBoards)) {
                module->PickGame(data);
            }
        } else {
            g_pickedGame = game;
            module->m_nextAction = SBLevelSelectModule::NEXT_PLAY;
        }
    }
}

// 0x80270C80
void SBLevelSelectModule::UpdateStartPrompt()
{
    m_menu.m_startPrompt->SetVisible(m_menu.m_pickedGames.m_size != 0 && m_state == STATE_BROWSE);
}

// 0x80270CD4
void SBLevelSelectModule::SetState(int a_state)
{
    switch (a_state) {
    case STATE_BROWSE:
        ShowCarousel();
        break;
    case STATE_START_TOURNAMENT:
        StartTournament();
        break;
    case STATE_SCOUT_START:
        GetOverlay()->SetOverlayStyle(OT_NONE);
        StartScoutOrb();
        LookAtTalentScout();
        if (g_gameData->m_profileType == 1) {
            m_menu.m_startPrompt->SetVisible(false);
        }
        if (g_gameData->m_profileType != 0) {
            m_menu.m_scoutPrompt->SetVisible(false);
        }
        break;
    case STATE_SCOUT_DONE:
        EndScoutOrb();
        break;
    case STATE_SCOUT_SPIN:
        {
            int count = m_menu.m_pickedGames.m_size;
            for (int i = 0; i < count; i++) {
                UnpickGame();
            }
        }
        break;
    case STATE_SCOUT_PICK:
        m_randomTurns = rand() % ((int)m_games.m_size / 2 - 1) + 1;
        m_turnCount = 0;
        m_takesInput = false;
        break;
    case STATE_LEAVE:
    default: {
        ModuleList* screen = GetShownScreen();
        if (screen != 0) {
            SBCharSelectModule* module = GetCharSelect(screen);
            if (module != 0) {
#if E3_DEMO_MODE
                // always to character select: E3 mode has no main menu to go back to
                m_nextAction = NEXT_CHAR_SELECT;
#else
                if (!module->m_isDone) {
                    module->Send("fail");
                    m_nextAction = NEXT_FRONT_END;
                } else {
                    m_nextAction = NEXT_CHAR_SELECT;
                }
#endif
            }
        }
        break;
    }
    }
    m_state = a_state;
    if (m_state == STATE_BROWSE) {
        if (g_gameData->m_profileType == 1) {
            UpdateStartPrompt();
        }
        if (g_gameData->m_profileType != 0) {
            m_menu.m_scoutPrompt->SetVisible(true);
        }
    }
}

// 0x80270FA0
bool SBLevelSelectModule::LoadResources()
{
    SetPriorityLoading(true);
    String buckle(g_buckleTexture);
    m_menu.m_layout->CacheResource(buckle.m_chars, "texture");
    m_menu.m_layout->CacheResource((buckle + String("_bronze")).m_chars, "texture");
    m_menu.m_layout->CacheResource((buckle + String("_silver")).m_chars, "texture");
    m_menu.m_layout->CacheResource(g_frameTexture, "texture");
    SetPriorityLoading(false);
    m_menu.m_layout->CacheResource("SBSpongeBoy.fon", "font");
    m_menu.m_layout->CacheResource(g_paragraphFont, "font");
    m_menu.m_layout->CacheResource(g_headingsFont, "font");
    int count = GetMiniGameCount();
    for (int i = 1; i < count; i++) {
        MiniGameInfo* data = GetMiniGame(i);
        if (data != 0) {
            m_menu.m_layout->CacheResource(data->m_hudTexture, "texture");
        }
        DrawLoadingFrame();
    }
    return true;
}

// Where the thumbnail so many places left of the middle one goes
static inline float GetThumbnailX(float a_places)
{
    return 0.6f - (0.2f * a_places + 0.15f);
}

// 0x80271174
bool SBLevelSelectModule::CreateWidgets()
{
    float width = m_hud->GetWidth() / 5.0f;
    float height = 128.0f * (width / 128.0f);
    float positionX = GetThumbnailX(floor(3.5));
    float uv[4] = {0.0f, 0.0f, 1.0f, 1.0f};

    m_menu.m_tree = AddNewWidget<MenuTreeWidget>(m_menu.m_layout, g_thumbnailMenuName);
    if (m_menu.m_tree == 0) {
        return false;
    }
    m_menu.m_titleSpinner = AddNewWidget<SpinnerWidget>(m_menu.m_layout, g_titleSpinnerName);
    if (m_menu.m_titleSpinner == 0) {
        return false;
    }
    m_menu.m_titleSpinner->m_useLayout = false;
    m_menu.m_titleSpinner->m_justify = JT_MIDDLE_CENTER;
    m_menu.m_titleSpinner->SetPosition(0.5f, 0.48f, 0.0f, 3);
    m_menu.m_titleSpinner->m_arrowPadding = 0.04f;

    m_menu.m_description = AddNewWidget<TextWidget>(m_menu.m_layout, g_blurbName);
    if (m_menu.m_description == 0) {
        return false;
    }
    SetWidgetColor(m_menu.m_description, 0xFF, 0xF2, 0, 0);
    m_menu.m_description->m_useLayout = false;
    m_menu.m_description->m_justify = JT_TOP_CENTER;
    m_menu.m_description->SetPosition(0.5f, 0.53f, 0.0f, 3);
    m_menu.m_description->SetFont(g_paragraphFont);
    m_menu.m_description->SetCharSpacing(1);
    m_menu.m_description->m_style = 4;

    m_menu.m_highScoreLabel = AddNewWidget<TextWidget>(m_menu.m_layout, "HighScore");
    if (m_menu.m_highScoreLabel == 0) {
        return false;
    }
    m_menu.m_highScoreLabel->SetTextId(String(g_highScoreTextId));
    SetWidgetColor(m_menu.m_highScoreLabel, 0xFF, 0x97, 3, 0);
    m_menu.m_highScoreLabel->m_useLayout = false;
    m_menu.m_highScoreLabel->m_justify = JT_MIDDLE_LEFT;
    m_menu.m_highScoreLabel->SetPosition(0.0f, 0.39f, 0.0f, 3);
    m_menu.m_highScoreLabel->SetFont(g_headingsFont);
    m_menu.m_highScoreLabel->SetCharSpacing(2);
    m_menu.m_highScoreLabel->SetScale(0.75f, 0.75f, 0.0f, 3);

    m_menu.m_highScore = AddNewWidget<TextWidget>(m_menu.m_layout, "HighScoreActual");
    if (m_menu.m_highScore == 0) {
        return false;
    }
    m_menu.m_highScore->SetText("0");
    SetWidgetColor(m_menu.m_highScore, 0xFF, 0x97, 3, 0);
    m_menu.m_highScore->m_useLayout = false;
    m_menu.m_highScore->m_justify = JT_TOP_RIGHT;
    m_menu.m_highScore->SetPosition(0.34f, 0.36f, 0.0f, 3);
    m_menu.m_highScore->SetFont(g_headingsFont);
    m_menu.m_highScore->SetCharSpacing(2);
    m_menu.m_highScore->SetScale(0.75f, 0.75f, 0.0f, 3);

    if (g_gameData->m_profileType == 1) {
        m_menu.m_startPrompt = AddNewWidget<TextWidget>(m_menu.m_layout, g_blurbName);
        if (m_menu.m_startPrompt == 0) {
            return false;
        }
        m_menu.m_startPrompt->SetTextId(String(g_startPromptTextId));
        SetWidgetColor(m_menu.m_startPrompt, 0xFF, 0x97, 3, 0);
        m_menu.m_startPrompt->m_useLayout = false;
        m_menu.m_startPrompt->m_justify = JT_BOTTOM_CENTER;
        m_menu.m_startPrompt->SetPosition(0.5f, 0.99f, 0.0f, 3);
        m_menu.m_startPrompt->SetFont(g_headingsFont);
        m_menu.m_startPrompt->SetCharSpacing(2);
        m_menu.m_startPrompt->SetScale(0.75f, 0.75f, 0.0f, 3);
        m_menu.m_startPrompt->SetVisible(false);
    }
    if (g_gameData->m_profileType != 0) {
        m_menu.m_scoutPrompt = AddNewWidget<TextWidget>(m_menu.m_layout, g_blurbName);
        if (m_menu.m_scoutPrompt == 0) {
            return false;
        }
        m_menu.m_scoutPrompt->SetTextId(String(g_scoutPromptTextId));
        SetWidgetColor(m_menu.m_scoutPrompt, 0xFF, 0xFF, 0xFF, 0);
        m_menu.m_scoutPrompt->m_useLayout = false;
        m_menu.m_scoutPrompt->m_justify = JT_MIDDLE_RIGHT;
        m_menu.m_scoutPrompt->SetPosition(1.0f, 0.39f, 0.0f, 3);
        m_menu.m_scoutPrompt->SetFont(g_headingsFont);
        m_menu.m_scoutPrompt->SetCharSpacing(2);
        m_menu.m_scoutPrompt->SetScale(0.8f, 0.8f, 0.0f, 3);
    }
    if (g_gameData->m_profileType == 0) {
        m_menu.m_storyPrompt = AddNewWidget<TextWidget>(m_menu.m_layout, g_blurbName);
        if (m_menu.m_storyPrompt == 0) {
            return false;
        }
        m_menu.m_storyPrompt->SetTextId(String(g_storyPromptTextId));
        SetWidgetColor(m_menu.m_storyPrompt, 0, 0, 0, 0);
        m_menu.m_storyPrompt->m_useLayout = false;
        m_menu.m_storyPrompt->m_justify = JT_MIDDLE_CENTER;
        m_menu.m_storyPrompt->SetPosition(0.5f, 0.8f, 0.0f, 3);
        m_menu.m_storyPrompt->SetFont(g_paragraphFont);
        m_menu.m_storyPrompt->SetCharSpacing(1);
        m_menu.m_storyPrompt->m_style = 4;
        m_menu.m_storyPrompt->SetScale(0.8f, 0.8f, 0.0f, 3);
    }

    int gameCount = GetGameCount();
    int index = 0;
    int count = gameCount >= 7 ? gameCount : 7;
    for (int i = 0; i < count; i++, index++) {
        if (index >= gameCount) {
            index %= gameCount;
        }
        String number;
        number.Format("%d", i);
        MiniGameInfo* data = GetGame(index);
        if (data != 0) {
            int game = GetMiniGameIndex(data->m_id);
            if ((float)i < 7.0f) {
                LevelThumbnail* item = new LevelThumbnail;
                item->m_game = data;
                CreateThumbnail(item, i, data->m_hudTexture, positionX);
                if (IsGameUnlocked(game)) {
                    item->m_padlock->SetVisible(false);
                } else {
                    item->m_padlock->SetVisible(true);
                }
                m_menu.m_tree->FindOrAddState(item->m_picture);
                m_menu.m_tree->SetOnEnter(item->m_picture, MenuCallback(OnThumbnailFocus, item));
                m_menu.m_tree->SetOnLeave(item->m_picture, MenuCallback(OnThumbnailLoseFocus, item));
                m_menu.m_tree->SetOnConfirm(item->m_picture, MenuCallback(OnThumbnailConfirm, item));
                if (m_menu.m_thumbnails.m_size != 0) {
                    int last = m_menu.m_thumbnails.m_size - 1;
                    TextureWidget* previous = m_menu.m_thumbnails[last]->m_picture;
                    m_menu.m_tree->SetBranch(previous, 1, item->m_picture);
                    m_menu.m_tree->SetBranch(item->m_picture, 0, previous);
                }
                m_menu.m_thumbnails.Add(item);
                if (i == 2 || i == 3) {
                    if (i == 3) {
                        if (IsGameUnlocked(game)) {
                            m_menu.m_description->SetTextId(
                                String(m_menu.m_thumbnails[i]->m_game->m_descriptionTextId));
                            ScoreLimit* score = g_gameData->FindScoreLimit(game);
                            String text("0");
                            if (score != 0) {
                                String value;
                                value.Format("%d", (int)score->m_bestScore);
                                m_menu.m_highScore->SetText(value);
                            }
                        } else {
                            m_menu.m_description->SetTextId(g_lockedBlurbTextId);
                            m_menu.m_highScore->SetText("0");
                        }
                    }
                    positionX += 0.25f;
                } else {
                    positionX += 0.2f;
                }
            }
            if (i < gameCount) {
                AddTitle(i, game, data->m_nameTextId);
            }
        }
    }
    int total = m_menu.m_thumbnails.m_size;
    if (gameCount > 0 && total > 0) {
        int last = m_menu.m_thumbnails.m_size - 1;
        m_menu.m_tree->SetBranch(m_menu.m_thumbnails[0]->m_picture, 0, m_menu.m_thumbnails[last]->m_picture);
        m_menu.m_tree->SetBranch(m_menu.m_thumbnails[last]->m_picture, 1, m_menu.m_thumbnails[0]->m_picture);
        m_menu.m_tree->CallAllOnLeave();
        m_menu.m_tree->GoTo(m_menu.m_thumbnails[3]->m_picture->m_name);
        CenterThumbnail(3);
    }
    m_menu.m_magnifier.m_shown = 0;

    m_menu.m_magnifier.m_background = AddNewWidget<TextureWidget>(m_menu.m_layout, "LeftMagnifyTexture");
    if (m_menu.m_magnifier.m_background == 0) {
        return false;
    }
    SetupSprite(m_menu.m_magnifier.m_background, g_blackSquareTexture, 0.5f, 0.22f, uv, width, height, 4, false, 2);
    m_menu.m_magnifier.m_background->m_justify = JT_MIDDLE_CENTER;
    m_menu.m_magnifier.m_background->SetScale(1.5f, 1.5f, 0.0f, 3);

    m_menu.m_magnifier.m_pictures[0] = AddNewWidget<TextureWidget>(m_menu.m_layout, "LeftMagnifyTexture");
    if (m_menu.m_magnifier.m_pictures[0] == 0) {
        return false;
    }
    int middle = m_menu.m_firstThumbnail + 3;
    if (middle > (int)(m_menu.m_thumbnails.m_size - 1)) {
        middle %= (int)m_menu.m_thumbnails.m_size;
    }
    SetupSprite(m_menu.m_magnifier.m_pictures[0], m_menu.m_thumbnails[middle]->m_picture->m_textureName.m_chars,
                0.35f, 0.22f, uv, width, height, 4, false, 2);
    m_menu.m_magnifier.m_pictures[0]->m_justify = JT_MIDDLE_LEFT;
    m_menu.m_magnifier.m_pictures[0]->SetScale(1.5f, 1.5f, 0.0f, 3);

    m_menu.m_magnifier.m_pictures[1] = AddNewWidget<TextureWidget>(m_menu.m_layout, "RightMagnifyTexture");
    if (m_menu.m_magnifier.m_pictures[1] == 0) {
        return false;
    }
    SetupSprite(m_menu.m_magnifier.m_pictures[1], g_buckleTexture, 0.65f, 0.22f, uv, width, height, 4, false, 2);
    m_menu.m_magnifier.m_pictures[1]->m_justify = JT_MIDDLE_RIGHT;
    m_menu.m_magnifier.m_pictures[1]->SetScale(1.5f, 1.5f, 0.0f, 3);
    m_menu.m_magnifier.m_pictures[1]->SetScaleX(0.0f, 0.0f, 3);

    m_menu.m_magnifier.m_padlocks[0] = AddNewWidget<TextureWidget>(m_menu.m_layout, "LeftMagnifyTexture");
    if (m_menu.m_magnifier.m_padlocks[0] == 0) {
        return false;
    }
    SetupSprite(m_menu.m_magnifier.m_padlocks[0], g_lockedTexture, 0.35f, 0.22f, uv, width, height, 4, false, 2);
    m_menu.m_magnifier.m_padlocks[0]->m_justify = JT_MIDDLE_LEFT;
    m_menu.m_magnifier.m_padlocks[0]->SetScale(1.5f, 1.5f, 0.0f, 3);
    middle = m_menu.m_firstThumbnail + 3;
    if (middle > (int)(m_menu.m_thumbnails.m_size - 1)) {
        middle %= (int)m_menu.m_thumbnails.m_size;
    }
    int game = GetMiniGameIndex(m_menu.m_thumbnails[middle]->m_game->m_id);
    m_menu.m_magnifier.m_padlocks[0]->SetVisible(!IsGameUnlocked(game));

    m_menu.m_magnifier.m_padlocks[1] = AddNewWidget<TextureWidget>(m_menu.m_layout, "RightMagnifyTexture");
    if (m_menu.m_magnifier.m_padlocks[1] == 0) {
        return false;
    }
    SetupSprite(m_menu.m_magnifier.m_padlocks[1], g_lockedTexture, 0.65f, 0.22f, uv, width, height, 4, false, 2);
    m_menu.m_magnifier.m_padlocks[1]->m_justify = JT_MIDDLE_RIGHT;
    m_menu.m_magnifier.m_padlocks[1]->SetScale(1.5f, 1.5f, 0.0f, 3);
    m_menu.m_magnifier.m_padlocks[1]->SetScaleX(0.0f, 0.0f, 3);

    m_menu.m_frame = AddNewWidget<TextureWidget>(m_menu.m_layout, g_focusedBorderName);
    if (m_menu.m_frame == 0) {
        return false;
    }
    {
        String buckle(g_buckleTexture);
        if (g_gameData->m_unlocks.m_playThruType == 0) {
            buckle += String("_bronze");
        } else if (g_gameData->m_unlocks.m_playThruType == 1) {
            buckle += String("_silver");
        }
        SetupSprite(m_menu.m_frame, buckle.m_chars, 0.5f, 0.22f, uv, width, height, 4, false, 2);
        m_menu.m_frame->SetScale(1.5f, 1.5f, 0.0f, 3);
    }
    return CreateClapperBoards() != 0;
}

// 0x8027264C
bool SBLevelSelectModule::DeleteWidgets()
{
    m_menu.m_layout->RemoveAllWidgets();
    for (unsigned int i = 0; i < m_menu.m_thumbnails.m_size; i++) {
        m_menu.m_thumbnails.m_data[i]->m_picture = 0;
        m_menu.m_thumbnails.m_data[i]->m_padlock = 0;
        m_menu.m_thumbnails.m_data[i]->m_goldFill = 0;
        m_menu.m_thumbnails.m_data[i]->m_border = 0;
        m_menu.m_thumbnails.m_data[i]->m_game = 0;
        if (m_menu.m_thumbnails.m_data[i] != 0) {
            delete m_menu.m_thumbnails.m_data[i];
            m_menu.m_thumbnails.m_data[i] = 0;
        }
    }
    m_menu.m_thumbnails.Clear();
    m_menu.m_titles.Clear();
    m_menu.m_pickedGames.Clear();
    m_menu.m_lastTreeState = String::EmptyString();
    m_menu.m_firstThumbnail = 0;
    m_menu.m_tree = 0;
    m_menu.m_frame = 0;
    m_menu.m_titleSpinner = 0;
    m_menu.m_description = 0;
    m_menu.m_highScoreLabel = 0;
    m_menu.m_highScore = 0;
    m_menu.m_scoutPrompt = 0;
    m_menu.m_startPrompt = 0;
    m_menu.m_storyPrompt = 0;
    m_menu.m_layout->RemoveAllWidgets();
    return true;
}

#if ALPHABETICAL_MINIGAMES
// A mini-game's title as the carousel shows it, in the game's language
static const unsigned short* GetGameTitle(int a_game)
{
    static const unsigned short s_noTitle = 0;
    const unsigned short* title;
    if (!GetTableString(GetMiniGame(a_game)->m_nameTextId, &title, 0)) {
        title = &s_noTitle;
    }
    return title;
}

static inline int FoldCase(unsigned short a_char)
{
    return a_char >= 'a' && a_char <= 'z' ? a_char - 'a' + 'A' : a_char;
}

// Whether a game's title sorts before another's
static bool IsTitleBefore(int a_game, int a_other)
{
    const unsigned short* title = GetGameTitle(a_game);
    const unsigned short* other = GetGameTitle(a_other);
    while (*title != 0 && FoldCase(*title) == FoldCase(*other)) {
        title++;
        other++;
    }
    return FoldCase(*title) < FoldCase(*other);
}

// Sorts the list by title, with the first title fourth: the carousel starts there, on
// its middle thumbnail
static void SortByTitle(Array<int>& a_games)
{
    const int MIDDLE_THUMBNAIL = 3;
    int count = a_games.m_size;
    for (int i = 1; i < count; i++) {
        int game = a_games.m_data[i];
        int place = i;
        for (; place > 0 && IsTitleBefore(game, a_games.m_data[place - 1]); place--) {
            a_games.m_data[place] = a_games.m_data[place - 1];
        }
        a_games.m_data[place] = game;
    }
    // the last ones go round to the front
    for (int i = 0; i < MIDDLE_THUMBNAIL && count > 1; i++) {
        int last = a_games.m_data[count - 1];
        for (int place = count - 1; place > 0; place--) {
            a_games.m_data[place] = a_games.m_data[place - 1];
        }
        a_games.m_data[0] = last;
    }
}
#endif

// 0x802727BC
// The picked group's games in story mode, otherwise all of them
void SBLevelSelectModule::BuildGameList()
{
    if (g_gameData->m_profileType == 0) {
        SBProfile* profile = g_gameData->GetProfile();
        if (profile->m_groupIndex > -1) {
            SBGameGroup* group = (unsigned int)profile->m_groupIndex < profile->m_groups.m_size
                                         ? profile->m_groups[profile->m_groupIndex]
                                         : 0;
            if (group != 0) {
                for (int i = 0; i < group->m_gameCount; i++) {
                    const char* id =
                        (unsigned int)i < group->m_gameCount ? group->m_games[i]->m_id : 0;
                    if (id != 0) {
                        m_games.Add(GetMiniGameIndex(id));
                    }
                }
            }
        }
    } else {
        int count = GetMiniGameCount();
        for (int i = 1; i < count; i++) {
            m_games.Add(i);
        }
#if ALPHABETICAL_MINIGAMES
        SortByTitle(m_games);
#endif
    }
}

// 0x8027290C
// The game at a place in the list (NULL if there's none)
MiniGameInfo* SBLevelSelectModule::GetGame(int a_index)
{
    if (m_games.m_size != 0) {
        return GetMiniGame(m_games.m_data[a_index]);
    }
    return 0;
}

// 0x8027294C
void SBLevelSelectModule::SetupSprite(TextureWidget* a_sprite, const char* a_texture,
                                      float a_positionX, float a_positionY, float* a_uv,
                                      float a_width, float a_height, int a_justify,
                                      bool a_useLayout, int a_addressMode)
{
    a_sprite->SetTexture(String(a_texture));
    a_sprite->SetPosition(a_positionX, a_positionY, 0.0f, 3);
    a_sprite->SetDimensions(a_width, a_height);
    a_sprite->m_justify = a_justify;
    a_sprite->SetTextureUV(a_uv[0], a_uv[1], a_uv[2], a_uv[3], 0.0f, 3);
    a_sprite->m_useLayout = a_useLayout;
    a_sprite->m_addressMode = a_addressMode;
}

// 0x80272A4C
void SBLevelSelectModule::PlaySound(const char* a_name, float a_time, bool a_restore, bool a_pauseMusic)
{
    if (g_world != 0) {
        static_cast<SBLevel*>(g_world)->PlaySound(a_time, a_name, a_restore, a_pauseMusic);
    }
}

// 0x80272A78
void SBLevelSelectModule::ShowCarousel()
{
    for (int i = 0; i < 7; i++) {
        bool isBorderShown = m_menu.m_thumbnails[i]->m_border->m_isVisible;
        int game = GetMiniGameIndex(m_menu.m_thumbnails[i]->m_game->m_id);
        m_menu.m_thumbnails[i]->m_picture->SetVisible(true);
        m_menu.m_thumbnails[i]->m_border->SetVisible(isBorderShown);
        m_menu.m_thumbnails[i]->m_padlock->SetVisible(!IsGameUnlocked(game));
    }
}

// 0x80272B74
void SBLevelSelectModule::CenterThumbnail(int a_index)
{
    GetMiniGameIndex(m_menu.m_thumbnails.m_data[a_index]->m_game->m_id);
    m_menu.m_thumbnails.m_data[a_index]->m_picture->SetPosition(0.5f, 0.22f, 0.0f, 3);
    m_menu.m_thumbnails.m_data[a_index]->m_picture->SetVisible(true);
    m_menu.m_thumbnails.m_data[a_index]->m_border->SetVisible(false);
    m_menu.m_thumbnails.m_data[a_index]->m_picture->SetScale(1.5f, 1.5f, 0.0f, 3);
    m_menu.m_thumbnails.m_data[a_index]->m_padlock->SetScale(1.5f, 1.5f, 0.0f, 3);
}

// Gives the thumbnail that goes to the other end the game after or before its new neighbour's.
// Only inlined.
inline void SBLevelSelectModule::SetNextGame(LevelThumbnail* a_item, int a_neighbour)
{
    int next = -1;
    if (m_menu.m_direction == 1) {
        next = IndexOfGame(m_games, GetMiniGameIndex(m_menu.m_thumbnails.m_data[a_neighbour]->m_game->m_id)) + 1;
        if (next >= (int)m_games.m_size) {
            next %= (int)m_games.m_size;
        }
    } else if (m_menu.m_direction == 0) {
        next = IndexOfGame(m_games, GetMiniGameIndex(m_menu.m_thumbnails.m_data[a_neighbour]->m_game->m_id)) - 1;
        if (next < 0) {
            next = m_games.m_size - 1;
        }
    }
    if (next > -1) {
        a_item->m_game = GetGame(next);
    }
}

// Hardly any time while the talent scout turns the carousel. Only inlined.
float SBLevelSelectModule::GetSlideTime()
{
    float time = 0.3f;
    if (GetState() == STATE_SCOUT_PICK || GetState() == STATE_SCOUT_SPIN) {
        time = 0.05f;
    }
    return time;
}

// 0x80272C58
// The thumbnail that fell off one end gets the next game of the list and goes to the other, and the
// middle one's description is shown
void SBLevelSelectModule::LayoutCarousel(float a_dt)
{
    float positionX = GetThumbnailX(floor(3.5));
    int count = m_menu.m_thumbnails.m_size;
    String state(m_menu.m_tree->GetStateName());
    if (strcmp(state.m_chars, m_menu.m_lastTreeState.m_chars) != 0) {
        m_menu.m_lastTreeState = state;
        if (m_menu.m_lastTreeState.GetHeader()->m_length != 0) {
            LevelThumbnail* moved = 0;
            if (m_menu.m_direction == 1) {
                int from = m_menu.m_firstThumbnail - 1;
                if (from < 0) {
                    from += count;
                }
                int to = from + 6;
                if (to >= count) {
                    to %= count;
                }
                moved = m_menu.m_thumbnails.m_data[from];
                moved->m_picture->SetPosition(m_menu.m_thumbnails.m_data[to]->m_picture->m_x,
                                              m_menu.m_thumbnails.m_data[to]->m_picture->m_y, 0.0f, 3);
                SetNextGame(m_menu.m_thumbnails.m_data[from], to);
                m_menu.m_thumbnails.m_data[from]->m_picture->SetTexture(
                    String(m_menu.m_thumbnails.m_data[from]->m_game->m_hudTexture));
            } else if (m_menu.m_direction == 0) {
                int to = m_menu.m_firstThumbnail + 1;
                if (to > count - 1) {
                    to %= count;
                }
                moved = m_menu.m_thumbnails.m_data[m_menu.m_firstThumbnail];
                moved->m_picture->SetPosition(m_menu.m_thumbnails.m_data[to]->m_picture->m_x,
                                              m_menu.m_thumbnails.m_data[to]->m_picture->m_y, 0.0f, 3);
                SetNextGame(m_menu.m_thumbnails.m_data[m_menu.m_firstThumbnail], to);
                m_menu.m_thumbnails.m_data[m_menu.m_firstThumbnail]->m_picture->SetTexture(
                    String(m_menu.m_thumbnails.m_data[m_menu.m_firstThumbnail]->m_game->m_hudTexture));
            }
            int index = m_menu.m_firstThumbnail;
            for (int i = 0; (float)i < 7.0f; i++, index++) {
                if (index >= count) {
                    index %= count;
                }
                if (i == 3) {
                    int game = GetMiniGameIndex(m_menu.m_thumbnails.m_data[index]->m_game->m_id);
                    if (IsGameUnlocked(game)) {
                        int players = 0;
                        ModuleList* screen = GetShownScreen();
                        if (screen != 0) {
                            SBCharSelectModule* module = GetCharSelect(screen);
                            if (module != 0) {
                                players = module->m_characterSelectNumPlayers;
                            }
                        }
                        m_menu.m_description->SetTextId(m_menu.m_thumbnails.m_data[index]->m_game->m_descriptionTextId);
                        if (stricmp(m_menu.m_thumbnails.m_data[index]->m_game->m_id, g_fewPlayersGame) == 0) {
                            m_hasFewEnoughPlayers = true;
                            if (players > 3) {
                                m_hasFewEnoughPlayers = false;
                                m_menu.m_description->SetTextId(g_tooManyPlayersTextId);
                            }
                        }
                        ScoreLimit* score = g_gameData->FindScoreLimit(game);
                        String text("0");
                        if (score != 0) {
                            String value;
                            value.Format("%d", (int)score->m_bestScore);
                            m_menu.m_highScore->SetText(value);
                        }
                    } else {
                        const char* id = m_menu.m_thumbnails.m_data[index]->m_game->m_id;
                        if (!stricmp(id, g_bronzeGame)) {
                            m_menu.m_description->SetTextId(g_bronzeHintTextId);
                        } else if (!stricmp(id, g_silverGame)) {
                            m_menu.m_description->SetTextId(g_silverHintTextId);
                        } else if (!stricmp(id, g_goldGame)) {
                            m_menu.m_description->SetTextId(g_goldHintTextId);
                        } else if (!stricmp(id, g_secondGoldGame)) {
                            m_menu.m_description->SetTextId(g_goldHintTextId);
                        } else {
                            m_menu.m_description->SetTextId(g_lockedBlurbTextId);
                        }
                        m_menu.m_highScore->SetText("0");
                    }
                }
                if (m_menu.m_direction == 0) {
                    if (i == 4) {
                        TextureWidget* picture = m_menu.m_thumbnails.m_data[index]->m_picture;
                        picture->SetPosition(0.55f, picture->m_y, 0.0f, 3);
                    }
                } else if (m_menu.m_direction == 1 && i == 2) {
                    TextureWidget* picture = m_menu.m_thumbnails.m_data[index]->m_picture;
                    picture->SetPosition(0.45f, picture->m_y, 0.0f, 3);
                }
                if (moved != m_menu.m_thumbnails.m_data[index]) {
                    float time = GetSlideTime();
#if QUICK_MENU_SCROLLING
                    // unless the talent scout makes it shorter still
                    if (time > SELECTOR_SLIDE_TIME) {
                        time = SELECTOR_SLIDE_TIME;
                    }
#endif
                    m_menu.m_thumbnails.m_data[index]->m_picture->SetPosition(positionX, 0.22f, time, 2);
                    int game = GetMiniGameIndex(m_menu.m_thumbnails.m_data[index]->m_game->m_id);
                    m_menu.m_thumbnails.m_data[index]->m_picture->SetVisible(true);
                    m_menu.m_thumbnails.m_data[index]->m_border->SetVisible(true);
                    m_menu.m_thumbnails.m_data[index]->m_padlock->SetVisible(!IsGameUnlocked(game));
                }
                if (m_menu.m_direction == 0) {
                    if (i == 3) {
                        positionX += 0.3f;
                    } else {
                        positionX += 0.2f;
                    }
                } else if (m_menu.m_direction == 1) {
                    if (i == 2) {
                        positionX += 0.3f;
                    } else {
                        positionX += 0.2f;
                    }
                }
            }
        }
    }
}

// 0x802735F8
void SBLevelSelectModule::CreateThumbnail(LevelThumbnail* a_item, int a_index,
                                          const char* a_texture, float a_positionX)
{
    float width = m_hud->GetWidth() / 5.0f;
    float height = 128.0f * (width / 128.0f);
    float uv[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    String number;
    number.Format("%d", a_index);

    a_item->m_picture = AddNewWidget<TextureWidget>(m_menu.m_layout, String("thumbnailImage_") + number);
    SetupSprite(a_item->m_picture, a_texture, a_positionX, 0.22f, uv, width, height - 5.0f, 4, false, 2);

    a_item->m_padlock = AddNewWidget<TextureWidget>(m_menu.m_layout, String("lockedImage_") + number);
    SetupSprite(a_item->m_padlock, g_lockedTexture, 0.0f, 0.0f, uv, width, height - 5.0f, 4, false, 2);
    a_item->m_padlock->SetPosRelativeToParent(true, true);
    SetWidgetAnchor(a_item->m_padlock, 0.5f, 0.5f);

    a_item->m_goldFill = AddNewWidget<TextureWidget>(m_menu.m_layout, String("tournamentImage_") + number);
    SetupSprite(a_item->m_goldFill, g_goldFillTexture, 0.0f, 0.0f, uv, width, height, 4, false, 2);
    a_item->m_goldFill->SetPosRelativeToParent(true, true);
    SetWidgetAnchor(a_item->m_goldFill, 0.5f, 0.5f);
    a_item->m_goldFill->SetVisible(false);

    a_item->m_border = AddNewWidget<TextureWidget>(m_menu.m_layout, String("borderImage_") + number);
    SetupSprite(a_item->m_border, g_frameTexture, 0.0f, 0.0f, uv, width, height, 4, false, 2);
    a_item->m_border->SetPosRelativeToParent(true, true);
    SetWidgetAnchor(a_item->m_border, 0.5f, 0.5f);

    a_item->m_picture->AttachChild(a_item->m_padlock);
    a_item->m_picture->AttachChild(a_item->m_goldFill);
    a_item->m_picture->AttachChild(a_item->m_border);
}

// 0x80273C14
bool SBLevelSelectModule::CreateClapperBoards()
{
    float step = 96.0f / m_hud->GetWidth();
    float gap = 0.01f;
    float left = 0.5f - (gap / 2.0f + (2.0f * step + gap));
    for (int i = 0; i < ARRAY_SIZE(m_menu.m_clapperBoards); i++) {
        if (!CreateClapperBoard(&m_menu.m_clapperBoards[i], i, gap + ((float)i * step + left), 0.8f)) {
            return false;
        }
    }
    return true;
}

// 0x80273D30
void SBLevelSelectModule::ShowClapperBoards(bool a_show)
{
    for (int i = 0; i < ARRAY_SIZE(m_menu.m_clapperBoards); i++) {
        m_menu.m_clapperBoards[i].m_board->SetVisible(a_show);
        m_menu.m_clapperBoards[i].m_image->SetVisible(false);
    }
}

// 0x80273DB0
bool SBLevelSelectModule::CreateClapperBoard(ClapperBoard* a_clapper, int a_index, float a_positionX,
                                             float a_positionY)
{
    float uv[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    uv[0] = s_clapperOpenUv[0];
    uv[2] = s_clapperOpenUv[1];
    float imageUv[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    String boardName;
    boardName.Format("ClapperBoard_%d", a_index);
    String imageName;
    imageName.Format("ClapperBoardGameImage_%d", a_index);

    a_clapper->m_board = AddNewWidget<TextureWidget>(m_menu.m_layout, boardName);
    if (a_clapper->m_board == 0) {
        return false;
    }
    SetupSprite(a_clapper->m_board, g_clapperTexture, a_positionX, a_positionY, uv, 96.0f, 96.0f, 4, false, 2);
    a_clapper->m_board->SetVisible(true);

    a_clapper->m_image = AddNewWidget<TextureWidget>(m_menu.m_layout, imageName);
    if (a_clapper->m_image == 0) {
        return false;
    }
    a_positionY += 18.0f / m_hud->GetHeight();
    SetupSprite(a_clapper->m_image, g_clapperBackTexture, a_positionX, a_positionY, imageUv, 70.0f, 40.0f, 4, false, 2);
    a_clapper->m_image->SetVisible(false);
    return true;
}

// 0x80274128
void SBLevelSelectModule::StartTournament()
{
    g_isGroupFinished = 0;
    g_gameData->GetProfile()->RemoveAllGroups();
    for (int i = 0; i < 4; i++) {
        ClearScores(g_gameData->GetProfile()->GetPlayer(i));
    }
    SBGameGroup* group = g_gameData->GetProfile()->AddGroup(g_tournamentGroupName);
    if (group != 0) {
        for (unsigned int i = 0; i < m_menu.m_pickedGames.m_size; i++) {
            group->AddGame(m_menu.m_pickedGames.m_data[i]);
        }
        int game = g_gameData->GetProfile()->PushGameIndex();
        SaveGame();
        SetNextLevel(game);
    }
}

// 0x802743A8
void SBLevelSelectModule::TurnBack(float a_dt)
{
    PlaySound(g_changeGameSound, 0.0f, false, false);
    m_nextAction = NEXT_SLIDE;
    m_menu.m_direction = 0;
    m_menu.m_tree->TakeBranch(m_menu.m_direction);
    m_menu.m_titleSpinner->DecrementSpinner();
    m_menu.m_firstThumbnail--;
    if (m_menu.m_firstThumbnail < 0) {
        m_menu.m_firstThumbnail += 7;
    }
    int from = m_menu.m_middleGame;
    m_menu.m_middleGame--;
    if (m_menu.m_middleGame < 0) {
        m_menu.m_middleGame += m_games.m_size;
    }
    SlideMagnifier(from, m_menu.m_middleGame, m_menu.m_direction);
    LayoutCarousel(a_dt);
}

// 0x8027448C
void SBLevelSelectModule::TurnForward(float a_dt)
{
    PlaySound(g_changeGameSound, 0.0f, false, false);
    m_nextAction = NEXT_SLIDE;
    m_menu.m_direction = 1;
    m_menu.m_tree->TakeBranch(m_menu.m_direction);
    m_menu.m_titleSpinner->IncrementSpinner();
    m_menu.m_firstThumbnail++;
    if (m_menu.m_firstThumbnail > 6) {
        m_menu.m_firstThumbnail %= 7;
    }
    int from = m_menu.m_middleGame;
    m_menu.m_middleGame++;
    if (m_menu.m_middleGame > (int)(m_games.m_size - 1)) {
        m_menu.m_middleGame %= (int)m_games.m_size;
    }
    SlideMagnifier(from, m_menu.m_middleGame, m_menu.m_direction);
    LayoutCarousel(a_dt);
}

// 0x8027459C
void SBLevelSelectModule::AddTitle(int a_index, int a_game, const char* a_titleTextId)
{
    String number;
    number.Format("%d", a_index);
    TextWidget* title = AddNewWidget<TextWidget>(
        m_menu.m_layout, (String("itemTitle_") + number).m_chars);
    title->SetFont(String(g_headingsFont));
    title->SetCharSpacing(2);
    title->m_useLayout = false;
    if (IsGameUnlocked(a_game)) {
        title->SetTextId(String(a_titleTextId));
    } else {
        title->SetTextId(String(g_lockedTitleTextId));
    }
    title->m_justify = JT_MIDDLE_CENTER;
    title->SetPosition(0.5f, 0.48f, 0.0f, 3);
    SetWidgetColor(title, 0xFF, 0xFF, 0xFF, 0);
    m_menu.m_titleSpinner->AddWidget(title);
    m_menu.m_titleSpinner->AttachChild(title);
    m_menu.m_titles.Add(title);
}

// 0x8027481C
// Leaving, the game's confirmation and the talent scout's pick take time
bool SBLevelSelectModule::UpdateTimedStates(float a_dt)
{
    if (GetState() == STATE_LEAVE && GetNextAction() == NEXT_CHAR_SELECT) {
        static_cast<LevelScreenBase*>(m_list)->SetState(6);
        m_nextAction = NEXT_DONE;
        return true;
    }
    if (GetState() == STATE_LEAVE && GetNextAction() == NEXT_FRONT_END) {
        static_cast<LevelScreenBase*>(m_list)->SetState(3);
        m_nextAction = NEXT_DONE;
        return true;
    }
    if ((GetState() == STATE_BROWSE || GetState() == STATE_SCOUT_PICK) &&
        GetNextAction() == NEXT_PLAY) {
        if (m_confirmTimer == 0.0f) {
            int middle = m_menu.m_firstThumbnail + 3;
            if (middle > (int)(m_menu.m_thumbnails.m_size - 1)) {
                middle %= (int)m_menu.m_thumbnails.m_size;
            }
            m_menu.m_thumbnails.m_data[middle]->m_picture->SetThrob(1.0f, 1.1f, 0.3f, 0.5f);
            m_menu.m_frame->SetThrob(1.0f, 1.1f, 0.3f, 0.5f);
            MiniGameInfo* data = GetMiniGame(g_pickedGame);
            if (data != 0 && strlen(data->m_selectSound) != 0) {
                PlaySound(data->m_selectSound, 0.0f, false, false);
            }
        }
        if (m_confirmTimer > 3.0f) {
            m_confirmTimer = 0.0f;
            if (g_input->m_masks[g_input->m_maskCount - 1] == PAD_LOCK) {
                g_input->PopMask(PAD_LOCK);
            }
            m_nextAction = NEXT_DONE;
            SaveGame();
            SetNextLevel(g_pickedGame);
        } else {
            m_confirmTimer += a_dt;
        }
        return true;
    }
    if (GetState() == STATE_BROWSE && GetNextAction() == NEXT_SLIDE) {
#if QUICK_MENU_SCROLLING
        if (m_stepTimer >= SELECTOR_STEP_TIME)
#else
        if (m_stepTimer >= 0.3f)
#endif
        {
            m_stepTimer = 0.0f;
            m_nextAction = NEXT_IDLE;
        } else {
            m_stepTimer += a_dt;
        }
        return true;
    }
    if (GetState() == STATE_SCOUT_START) {
        if (m_stateTimer >= 0.8f) {
            m_stateTimer = 0.0f;
            m_spinDuration = RandRange(1.25f * 0.33f, 1.25f);
            SetState(STATE_SCOUT_SPIN);
            m_nextAction = NEXT_SLIDE;
            TurnForward(a_dt);
            m_isSpinningBack = rand() % 2 == 0;
            m_turnCount++;
        } else {
            m_stateTimer += a_dt;
        }
        return true;
    }
    if (GetState() == STATE_SCOUT_DONE) {
        if (m_stateTimer >= 1.0f) {
            m_stateTimer = 0.0f;
            m_turnCount = 0;
            m_randomTurns = 0;
            m_nextAction = NEXT_IDLE;
            SetState(STATE_BROWSE);
            RestoreCamera();
            if (g_gameData->m_profileType == 1) {
                GetOverlay()->SetOverlayStyle(OT_BACK);
            } else {
                GetOverlay()->SetOverlayStyle(OT_BROWSE_BACK_ACCEPT);
            }
        } else {
            m_stateTimer += a_dt;
        }
        return true;
    }
    if (GetState() == STATE_SCOUT_SPIN && GetNextAction() == NEXT_SLIDE) {
        if (m_stateTimer >= m_spinDuration) {
            m_stepTimer = 0.0f;
            m_stateTimer = 0.0f;
            SetState(STATE_SCOUT_PICK);
            TurnForward(a_dt);
            m_isSpinningBack = false;
            m_turnCount++;
        } else {
            if (m_stepTimer >= 0.05f) {
                m_stepTimer = 0.0f;
                if (m_isSpinningBack) {
                    TurnBack(a_dt);
                } else {
                    TurnForward(a_dt);
                }
            } else {
                m_stepTimer += a_dt;
            }
            m_stateTimer += a_dt;
        }
        return true;
    }
    if (GetState() == STATE_SCOUT_PICK && GetNextAction() == NEXT_SLIDE) {
        if (m_stepTimer >= 0.05f) {
            m_stepTimer = 0.0f;
            int middle = m_menu.m_firstThumbnail + 3;
            if (middle > (int)(m_menu.m_thumbnails.m_size - 1)) {
                middle %= (int)m_menu.m_thumbnails.m_size;
            }
            CenterThumbnail(middle);
            if (m_turnCount == m_randomTurns) {
                MiniGameInfo* data = GetGame(m_menu.m_middleGame);
                if (data != 0) {
                    bool isAllowed = true;
                    if (stricmp(data->m_id, g_fewPlayersGame) == 0) {
                        ModuleList* screen = GetShownScreen();
                        if (screen != 0) {
                            SBCharSelectModule* module = GetCharSelect(screen);
                            if (module != 0 && module->m_characterSelectNumPlayers > 3) {
                                isAllowed = false;
                            }
                        }
                    }
                    if (isAllowed && IsGameUnlocked(GetMiniGameIndex(data->m_id))) {
                        if (g_gameData->m_profileType == 1) {
                            PickGame(data);
                            if (m_menu.m_pickedGames.m_size == ARRAY_SIZE(m_menu.m_clapperBoards)) {
                                SetState(STATE_SCOUT_DONE);
                            } else {
                                m_randomTurns = rand() % ((int)m_games.m_size / 2 - 1) + 1;
                                m_turnCount = 0;
                                if (rand() % (int)m_games.m_size % 2 == 0) {
                                    TurnForward(a_dt);
                                    m_isSpinningBack = false;
                                } else {
                                    TurnBack(a_dt);
                                    m_isSpinningBack = true;
                                }
                                m_turnCount++;
                            }
                        } else {
                            m_takesInput = true;
                            SetState(STATE_SCOUT_DONE);
                        }
                    } else if (m_isSpinningBack) {
                        TurnBack(a_dt);
                    } else {
                        TurnForward(a_dt);
                    }
                } else {
                    m_nextAction = NEXT_IDLE;
                }
            } else {
                if (m_isSpinningBack) {
                    TurnBack(a_dt);
                } else {
                    TurnForward(a_dt);
                }
                m_turnCount++;
            }
        } else {
            m_stepTimer += a_dt;
        }
        return true;
    }
    return false;
}

// 0x80275844
bool SBLevelSelectModule::LookAtTalentScout()
{
    if (!m_isCameraMoved) {
        Camera* camera = static_cast<Camera*>(GetObject(m_cameraHandle));
        if (camera != 0 && camera->m_viewport != 0) {
            m_previousCamera = camera->m_viewport->GetCamera();
            camera->m_viewport->CameraPop(0.6f);
            m_isCameraMoved = true;
        }
    }
    return true;
}

// 0x802758E8
bool SBLevelSelectModule::RestoreCamera()
{
    if (m_isCameraMoved) {
        Viewport* view = g_viewportManager->m_current;
        if (m_previousCamera != 0 && view != 0) {
            view->PushCamera(m_previousCamera, false, 0.6f);
            m_isCameraMoved = false;
        }
    }
    return true;
}

// 0x80275950
void SBLevelSelectModule::StartScoutOrb()
{
    GameObject* scout = g_world->FindObject("OBJ_Talent_Scout");
    if (scout != 0) {
        CallScriptFunction(scout, "PlayStartOrbAnims");
    }
}

// 0x80275998
void SBLevelSelectModule::EndScoutOrb()
{
    GameObject* scout = g_world->FindObject("OBJ_Talent_Scout");
    if (scout != 0) {
        CallScriptFunction(scout, "PlayEndOrbAnims");
    }
}

// 0x802759E0
// The picture shown leaves and the other one comes in
bool SBLevelSelectModule::SlideMagnifier(int a_from, int a_to, int a_direction)
{
    MiniGameInfo* oldGame = GetGame(a_from);
    MiniGameInfo* newGame = GetGame(a_to);
    if (oldGame != 0 && newGame != 0) {
        float time = GetSlideTime();
        SBLevelSelectModuleMagnifier& magnifier = m_menu.m_magnifier;
        unsigned char other = magnifier.m_shown == 0;
        if (m_menu.m_direction == 1) {
            magnifier.m_pictures[magnifier.m_shown]->m_justify = JT_MIDDLE_LEFT;
            magnifier.m_pictures[magnifier.m_shown]->SetPosition(0.35f, 0.22f, 0.0f, 3);
            magnifier.m_pictures[magnifier.m_shown]->SetTextureU(0.0f, 1.0f, 0.0f, 3);
            magnifier.m_pictures[magnifier.m_shown]->SetTexture(String(oldGame->m_hudTexture));
            magnifier.m_pictures[magnifier.m_shown]->SetScaleX(0.0f, time, 2);
            magnifier.m_pictures[magnifier.m_shown]->SetTextureU(1.0f, 1.0f, time, 2);
            magnifier.m_padlocks[magnifier.m_shown]->m_justify = JT_MIDDLE_LEFT;
            magnifier.m_padlocks[magnifier.m_shown]->SetPosition(0.35f, 0.22f, 0.0f, 3);
            magnifier.m_padlocks[magnifier.m_shown]->SetTextureU(0.0f, 1.0f, 0.0f, 3);
            magnifier.m_padlocks[magnifier.m_shown]->SetVisible(!IsGameUnlocked(GetMiniGameIndex(oldGame->m_id)));
            magnifier.m_padlocks[magnifier.m_shown]->SetScaleX(0.0f, time, 2);
            magnifier.m_padlocks[magnifier.m_shown]->SetTextureU(1.0f, 1.0f, time, 2);
            magnifier.m_pictures[other]->m_justify = JT_MIDDLE_RIGHT;
            magnifier.m_pictures[other]->SetPosition(0.65f, 0.22f, 0.0f, 3);
            magnifier.m_pictures[other]->SetTextureU(0.0f, 0.0f, 0.0f, 3);
            magnifier.m_pictures[other]->SetTexture(String(newGame->m_hudTexture));
            magnifier.m_pictures[other]->SetScaleX(1.5f, time, 2);
            magnifier.m_pictures[other]->SetTextureU(0.0f, 1.0f, time, 2);
            magnifier.m_padlocks[other]->m_justify = JT_MIDDLE_RIGHT;
            magnifier.m_padlocks[other]->SetPosition(0.65f, 0.22f, 0.0f, 3);
            magnifier.m_padlocks[other]->SetTextureU(0.0f, 0.0f, 0.0f, 3);
            magnifier.m_padlocks[other]->SetVisible(!IsGameUnlocked(GetMiniGameIndex(newGame->m_id)));
            magnifier.m_padlocks[other]->SetScaleX(1.5f, time, 2);
            magnifier.m_padlocks[other]->SetTextureU(0.0f, 1.0f, time, 2);
            magnifier.m_shown = other;
        } else if (m_menu.m_direction == 0) {
            magnifier.m_pictures[other]->m_justify = JT_MIDDLE_LEFT;
            magnifier.m_pictures[other]->SetPosition(0.35f, 0.22f, 0.0f, 3);
            magnifier.m_pictures[other]->SetTextureU(1.0f, 1.0f, 0.0f, 3);
            magnifier.m_pictures[other]->SetTexture(String(newGame->m_hudTexture));
            magnifier.m_pictures[other]->SetScaleX(1.5f, time, 2);
            magnifier.m_pictures[other]->SetTextureU(0.0f, 1.0f, time, 2);
            magnifier.m_padlocks[other]->m_justify = JT_MIDDLE_LEFT;
            magnifier.m_padlocks[other]->SetPosition(0.35f, 0.22f, 0.0f, 3);
            magnifier.m_padlocks[other]->SetTextureU(1.0f, 1.0f, 0.0f, 3);
            magnifier.m_padlocks[other]->SetVisible(!IsGameUnlocked(GetMiniGameIndex(newGame->m_id)));
            magnifier.m_padlocks[other]->SetScaleX(1.5f, time, 2);
            magnifier.m_padlocks[other]->SetTextureU(0.0f, 1.0f, time, 2);
            magnifier.m_pictures[magnifier.m_shown]->m_justify = JT_MIDDLE_RIGHT;
            magnifier.m_pictures[magnifier.m_shown]->SetPosition(0.65f, 0.22f, 0.0f, 3);
            magnifier.m_pictures[magnifier.m_shown]->SetTextureU(0.0f, 1.0f, 0.0f, 3);
            magnifier.m_pictures[magnifier.m_shown]->SetTexture(String(oldGame->m_hudTexture));
            magnifier.m_pictures[magnifier.m_shown]->SetScaleX(0.0f, time, 2);
            magnifier.m_pictures[magnifier.m_shown]->SetTextureU(0.0f, 0.0f, time, 2);
            magnifier.m_padlocks[magnifier.m_shown]->m_justify = JT_MIDDLE_RIGHT;
            magnifier.m_padlocks[magnifier.m_shown]->SetPosition(0.65f, 0.22f, 0.0f, 3);
            magnifier.m_padlocks[magnifier.m_shown]->SetTextureU(0.0f, 1.0f, 0.0f, 3);
            magnifier.m_padlocks[magnifier.m_shown]->SetVisible(!IsGameUnlocked(GetMiniGameIndex(oldGame->m_id)));
            magnifier.m_padlocks[magnifier.m_shown]->SetScaleX(0.0f, time, 2);
            magnifier.m_padlocks[magnifier.m_shown]->SetTextureU(0.0f, 0.0f, time, 2);
            magnifier.m_shown = other;
        }
        return true;
    }
    return false;
}

static inline MenuNav* GetMenuNav()
{
    return &g_menuNav;
}

// 0x80276168
void SBLevelSelectModule::LockOtherPads(bool a_lock)
{
    if (a_lock) {
        if (g_input->m_masks[g_input->m_maskCount - 1] != PAD_LOCK) {
            g_input->PushMask(PAD_LOCK);
        }
        if (g_gameData->m_profileType != 0) {
            for (int i = 0; i < 4; i++) {
                if (i != m_choosingPad) {
                    GetMenuNav()->SetPadRead(i, false);
                }
            }
        }
        m_arePadsLocked = true;
    } else {
        if (g_input->m_masks[g_input->m_maskCount - 1] == PAD_LOCK) {
            g_input->PopMask(PAD_LOCK);
        }
        if (g_gameData->m_profileType != 0) {
            for (int i = 0; i < 4; i++) {
                GetMenuNav()->SetPadRead(i, true);
            }
        }
        m_arePadsLocked = false;
    }
}

// 0x80276324
// Never held
bool SBLevelSelectModule::IsInputHeld()
{
    return false;
}
