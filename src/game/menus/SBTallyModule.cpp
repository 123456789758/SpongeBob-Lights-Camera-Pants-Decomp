// The file name is made up (the original's isn't known).
// The tally screen (the game's "Tally" module): counts the players' scores up in columns, shows the
// goal, the places, the winner and confetti, then saves and shows the unlock screen or the menu to
// go on from. The names are made up; unknown things keep their address names.

#include <math.h>
#include <string.h>

#include "engine/macros.h"
#include "game/menus/SBTallyModule.h"
#include "game/minigames/sandstadium/jigonthebrig/IThink_SD_Player.h"
#include "game/ui/widgets/TextWidget.h"
#include "game/ui/widgets/TextureWidget.h"
#include "game/ui/OverlayLayout.h"
#include "game/ui/widgets/AnimatedTextureWidget.h"
#include "game/ui/widgets/MenuTreeWidget.h"
#include "game/system/SBGameGroup.h"
#include "game/system/SBGame.h"
#include "game/ui/SBScreenFxModule.h"
#include "game/rendering/PrimitivePasses.h"
#include "game/menus/SBFSMDisplayModule.h"
#include "game/system/GameMain.h"
#include "game/system/SBLevel.h"
#include "game/rendering/Viewport.h"
#include "game/system/SBLevelModule.h"
#include "game/UnlockIds.h"
#include "engine/input/Gamepad.h"
#include "engine/input/Input.h"
#include "engine/sound/StringArray.h"
#include "engine/sound/SoundManager.h"

// SBScreenFxModule.cpp
void Destroy(FlashInstance* a_movie);
extern SBScreenFxModule* g_screenFx;

extern MenuFSM* g_memCardFSM;

extern Input* g_input;
extern unsigned char g_isGroupFinished;
extern int g_frontEndEntryPoint;
extern const char* g_displayModuleName;

// The texture coordinates of the board and of the bars
static const float s_boardUv[4] = {0.0f, 0.0f, 1.0f, 1.0f};
static const float s_barUv[4] = {0.0f, 0.0f, 1.0f, 4.0f};

// The names used on the save and menu screens
static const char s_confetti[] = "rwf_confeti.rwf";
static const char s_saveLayout[] = "ConfirmSaveFSMLayout";
static const char s_saveBackground[] = "ConfirmSaveBackground";
static const char s_greenScreen[] = "tex_fe_greenscreen";
static const char s_menuFont[] = "sbpausemenu.fon";
static const char s_loadAnim[] = "tx8_fe_load_anim";
static const char s_saveIcon[] = "AnimatedSaveIcon";

#pragma explicit_zero_data on
int g_minGameIndex = 0;
#pragma explicit_zero_data reset
// The games that winning the story unlocks, by the level played
const char* g_bronzeUnlockGame = "mg_0003";
const char* g_silverUnlockGame = "mg_0097";
const char* g_goldUnlockGame = "mg_0008";
// The goal bar's texture for each level, and the text ids of the roles and of their points
const char* g_medalTextures[3] = {"tex_hud_tally_bronze", "tex_hud_tally_silver",
                               "tex_hud_tally_gold"};
const char* g_roleTextIds[8] = {"999-810", "999-811", "999-812", "999-813",
                               "999-814", "999-815", "999-816", "999-817"};
const char* g_rolePointsTextIds[3] = {"999-850", "999-851", "999-852"};

// The head textures' frames (ResetForWinner's [0] is the winner's)
float g_headUvs[4][4] = {
    {0.0f, 0.0f, 0.25f, 1.0f},
    {0.25f, 0.0f, 0.5f, 1.0f},
    {0.5f, 0.0f, 0.75f, 1.0f},
    {0.75f, 0.0f, 1.0f, 1.0f},
};

// The menu's text ids: the usual ones, then a tournament's
const char* g_menuTextIds[3] = {"999-410", "999-411", "999-412"};
const char* g_tournamentMenuTextIds[3] = {"999-413", "999-414", "999-412"};

// The limits of g_frontEndEntryPoint, where the front end is entered
#pragma explicit_zero_data on
int g_tallyMinEntryPoint = 0;
#pragma explicit_zero_data reset
int g_tallyMaxEntryPoint = 10;

// A character's name and its head's texture
struct TallyHead {
    TallyHead(const char* a_name, const char* a_texture) : m_name(a_name), m_texture(a_texture) {}

    /* 0x00 */ const char* m_name;
    /* 0x04 */ const char* m_texture;
};
extern TallyHead g_tallyHeads[6];

// The texture of a character's head (NULL if there's none)
static inline const char* FindHeadTexture(const char* a_character) {
    for (int i = 0; i < ARRAY_SIZE(g_tallyHeads); i++) {
        int diff = stricmp(String(g_tallyHeads[i].m_name).CStr(), a_character);
        if (diff == 0) {
            return g_tallyHeads[i].m_texture;
        }
    }
    return 0;
}

// Covers a screen with four green screen sprites, named by the format and their number (a macro:
// the sprite's name is a local of the function that uses it)
#define ADD_GREEN_SCREEN(a_screen, a_format)                              \
    for (unsigned int i = 0; i < 4; i++) {                            \
        String name;                                         \
        name.Format(a_format, i);                                  \
        TextureWidget* sprite = static_cast<TextureWidget*>(      \
            (a_screen)->AddWidget(name.CStr(), WT_TEXTURE, -1));        \
        if (sprite != 0) {                                            \
            sprite->SetTexture(s_greenScreen);                        \
            if (i == 0) {                                             \
                sprite->SetPosition(0.2f, 0.2f, 0.0f, 3);             \
                sprite->SetTextureUV(1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 3); \
            } else if (i == 1) {                                      \
                sprite->SetPosition(0.8f, 0.2f, 0.0f, 3);             \
                sprite->SetTextureUV(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3); \
            } else if (i == 2) {                                      \
                sprite->SetPosition(0.8f, 0.8f, 0.0f, 3);             \
                sprite->SetTextureUV(0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 3); \
            } else {                                                  \
                sprite->SetPosition(0.2f, 0.8f, 0.0f, 3);             \
                sprite->SetTextureUV(1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 3); \
            }                                                         \
            Vector2 size;                                    \
            size.x = 0.6f;                                         \
            size.y = 0.6f;                                         \
            sprite->SetExtents(&size);                                   \
            sprite->m_justify = JT_MIDDLE_CENTER;                                        \
            sprite->m_useLayout = false;                                    \
            sprite->m_addressMode = AM_CLAMP;                                        \
        }                                                             \
    }

// The entry point kept within its limits
static inline int LimitEntryPoint(int a_entryPoint) {
    if (g_tallyMinEntryPoint > a_entryPoint) {
        return g_tallyMinEntryPoint;
    } else if (g_tallyMaxEntryPoint < a_entryPoint) {
        return g_tallyMaxEntryPoint;
    } else {
        return a_entryPoint;
    }
}

// The settings of the game called name
static inline ScoreLimit* GetGameRecord(SBGameData* a_profiles, const char* a_name) {
    return a_profiles->FindScoreLimit(GetMiniGameIndex(a_name));
}

// 0x8025A154
SBTallyModule::SBTallyModule()
    : m_saveScreen(0),
      m_saveBackground(0),
      m_isFadingIn(false),
      m_menuScreen(0),
      m_menuBackground(0),
      unk118(0),
      m_isMenuNew(false),
      m_unlockScreen(0),
      m_unlockBackground(0),
      m_unlockTitle(0),
      m_unlockText(0),
      m_isUnlockScreenNew(false) {
    m_state = 0;
    m_hud = 0;
    m_timer = 0.0f;
    m_isSkipping = false;
    m_isCounted = false;
    m_isSaving = false;
    m_saveState = 0;
    m_countSound = 0;
    m_isTieBreakOver = false;
    m_unlockMessageKind = -1;
    m_playsWinnerLine = false;
    m_winner = "";
    m_isMenuNew = false;
    m_isWinnerNew = false;
    m_nextScreen = 0;
    m_isGroupOver = false;
    m_isSaveIconMade = false;
    m_saveTime = 0.0f;
    m_busyTime = 0.0f;
    m_showsUnlockScreen = false;
    m_isAudition = false;
    unk178 = -1;
    m_isTied = false;
    unk180 = -1;
}

// 0x8025A348
SBTallyModule::~SBTallyModule() {
}

// Which kind of game the profiles are playing
static inline int GetProfileType(const SBGameData* a_profiles) { return a_profiles->m_profileType; }

// 0x8025A3EC
float SBTallyModule::GetScores(PlayerRecord* a_player, float* a_first, float* a_second,
                               float* a_third) {
    float total;
    total = *a_first = *a_second = *a_third = 0.0f;
    int index = g_gameData->GetProfile()->m_groupIndex;
    if (index >= 0 && index < GetCutSceneCharacterCount()) {
        SBGameGroup* group = g_gameData->GetProfile()->m_groups[index];
        if (g_gameData->m_profileType == 0) {
            *a_first = a_player->GetProgressiveScore(group->m_games[0]->m_id);
            *a_second = a_player->GetProgressiveScore(group->m_games[1]->m_id);
            *a_third = a_player->GetProgressiveScore(group->m_games[2]->m_id);
            total = *a_third + (*a_first + *a_second);
        } else {
            Array<int> seen;
            for (int i = 0; i < group->m_gameCount; i++) {
                bool found = false;
                String name(group->m_games[i]->m_id);
                int game = GetMiniGameIndex(name.CStr());
                for (unsigned int j = 0; j < seen.m_size; j++) {
                    if (game == seen[j]) {
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    total += a_player->GetProgressiveScore(name.CStr());
                    seen.Add(game);
                }
            }
            *a_first = total;
            seen.Clear();
        }
    }
    return total;
}

// The current profile's player at the index (NULL if there's no such player)
static inline PlayerRecord* GetCurrentPlayer(int a_index) {
    SBProfile* profile = g_gameData->GetProfile();
    if (profile->IsValidPlayer(a_index)) {
        return &profile->m_players[a_index];
    }
    return 0;
}

// The best score among the players, keeping its player's name; a tie picks one at random.
// Inlined into Update.
float SBTallyModule::FindBestScore() {
    float max = 0.0f;
    int i;
    for (i = 0; i < 4; i++) {
        PlayerRecord* player = GetCurrentPlayer(i);
        if (player->m_lastScore > max) {
            max = player->m_lastScore;
            m_winner = player->m_name;
        } else if (fabsf(player->m_lastScore - max) < 1e-6f &&
                   RandRange(0.0f, 1.0f) > 0.5f) {
            m_winner = player->m_name;
        }
    }
    return max;
}

// The goal of the picked group: each mini-game's points times its share for the difficulty...
static inline float GetGoalSum() {
    float sum = 0.0f;
    int index = g_gameData->GetProfile()->m_groupIndex;
    int level = g_gameData->m_unlocks.m_playThruType;
    if (index >= 0 && index < GetCutSceneCharacterCount()) {
        SBGameGroup* group = g_gameData->GetProfile()->m_groups.m_data[index];
        for (int i = 0; i < group->m_gameCount; i++) {
            ScoreLimit* tune = GetGameRecord(g_gameData, group->m_games[i]->m_id);
#if HALF_LENGTH_MINIGAMES
            sum += tune->GetMaxScore() * tune->m_goalShares[level];
#else
            sum += tune->m_maxScore * tune->m_goalShares[level];
#endif
        }
    }
    return sum;
}

// ... and the points they're divided by
static inline float GetGoalMaxScore() {
    float weight = 0.0f;
    int index = g_gameData->GetProfile()->m_groupIndex;
    if (index >= 0 && index < GetCutSceneCharacterCount()) {
        SBGameGroup* group = g_gameData->GetProfile()->m_groups.m_data[index];
        for (int i = 0; i < group->m_gameCount; i++) {
            ScoreLimit* tune = GetGameRecord(g_gameData, group->m_games[i]->m_id);
            weight += tune->GetMaxScore();
        }
    }
    return weight;
}

#if HALF_LENGTH_MINIGAMES
// Puts a_number in place of the number in a widget's text
static void ReplaceNumber(TextWidget* a_widget, int a_number) {
    const char* text = a_widget->GetText()->CStr();
    const char* start = text;
    while (*start != 0 && (*start < '0' || *start > '9')) {
        start++;
    }
    if (*start == 0) {
        return;
    }
    const char* end = start;
    while (*end >= '0' && *end <= '9') {
        end++;
    }
    String changed;
    changed.Format("%.*s%d%s", start - text, text, a_number, end);
    a_widget->SetText(changed);
}
#endif

// 0x8025A604
bool SBTallyModule::Start() {
    Vector2 barSize;
    m_widgets.m_layout = m_hud->AddLayout("TallyScreen", String::EmptyString());
    if (m_widgets.m_layout == 0) {
        return false;
    }
    m_widgets.m_layout->m_enterTransition = 1;
    m_widgets.m_layout->m_exitTransition = 2;

    m_widgets.m_fullBackground = static_cast<TextureWidget*>(
        m_widgets.m_layout->AddWidget("FullBackground", WT_TEXTURE, -1));
    if (m_widgets.m_fullBackground == 0) {
        return false;
    }
    m_widgets.m_fullBackground->SetTexture("tex_fe_blacksolid");
    m_widgets.m_fullBackground->SetTextureUV(0.0f, 0.0f, 2.0f, 2.0f, 0.0f, 3);
    m_widgets.m_fullBackground->m_justify = JT_MIDDLE_CENTER;
    m_widgets.m_fullBackground->SetPosition(0.5f, 0.5f, 0.0f, 3);
    Vector2 fullSize;
    fullSize.x = 1.4f;
    fullSize.y = 1.4f;
    m_widgets.m_fullBackground->SetExtents(&fullSize);
    m_widgets.m_fullBackground->SetAlpha(0.7f, 0.0f);
    m_widgets.m_fullBackground->m_useLayout = false;
    m_widgets.m_fullBackground->Init();
    m_widgets.m_fullBackground->Update(0.0f);

    m_widgets.m_board =
        static_cast<TextureWidget*>(m_widgets.m_layout->AddWidget("Background", WT_TEXTURE, -1));
    if (m_widgets.m_board == 0) {
        return false;
    }
    m_widgets.m_board->SetTexture("tx8_hud_tallyboard");
    m_widgets.m_board->SetTextureUV(s_boardUv[0], s_boardUv[1], s_boardUv[2], s_boardUv[3],
                                    0.0f, 3);
    m_widgets.m_board->m_justify = JT_TOP_CENTER;
    m_widgets.m_board->SetPosition(0.5f, -0.05f, 0.0f, 3);
    Vector2 boardSize;
    boardSize.x = 0.95f;
    boardSize.y = 0.975f;
    m_widgets.m_board->SetExtents(&boardSize);
    m_widgets.m_board->m_useLayout = false;
    m_widgets.m_board->Init();
    m_widgets.m_board->Update(0.0f);

    m_widgets.m_title = static_cast<TextWidget*>(m_widgets.m_layout->AddWidget("Title", WT_TEXT, -1));
    m_widgets.m_title->SetFont("sbtallytitle.fon");
    m_widgets.m_title->SetTextId("999-400");
    m_widgets.m_title->SetPosRelativeToParent(true, true);
    m_widgets.m_title->SetParentAnchor(0.5f, 0.1f);
    m_widgets.m_title->m_justify = JT_TOP_CENTER;
    m_widgets.m_title->m_useLayout = false;
    m_widgets.m_title->SetPosition(0.0f, 0.0f, 0.0f, 3);
    m_widgets.m_title->Init();
    m_widgets.m_title->Update(0.0f);
    m_widgets.m_board->AttachChild(m_widgets.m_title);

    if (g_gameData->m_profileType == 0) {
        float sum = GetGoalSum();
        float weight = GetGoalMaxScore();
        float goal = 0.0f;
        if (weight > 1e-6f) {
            goal = sum / weight;
        }

        m_widgets.m_goalBar =
            static_cast<TextureWidget*>(m_widgets.m_layout->AddWidget("GoalBar", WT_TEXTURE, -1));
        if (m_widgets.m_goalBar != 0) {
            int medal = g_gameData->m_unlocks.m_playThruType;
            m_widgets.m_goalBar->SetTexture(g_medalTextures[medal]);
            m_widgets.m_goalBar->SetTextureUV(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3);
            m_widgets.m_goalBar->m_justify = JT_BOTTOM_CENTER;
            m_widgets.m_goalBar->SetPosRelativeToParent(true, true);
            float height = 0.9f * (m_widgets.m_board->m_extents.y - m_widgets.m_title->m_extents.y);
            float bottom = height - 0.55f * height;
            m_widgets.m_goalBar->SetParentAnchor(0.5f, (1.0f - goal) * (height - bottom) + bottom);
            m_widgets.m_goalBar->SetPosition(0.0f, 0.0f, 0.0f, 3);
            m_widgets.m_goalBar->m_useLayout = false;
            m_widgets.m_board->AttachChild(m_widgets.m_goalBar);
            m_widgets.m_goalBar->Init();
            m_widgets.m_goalBar->Update(0.0f);
            m_widgets.m_goalBar->SetVisible(false);
            barSize = m_widgets.m_goalBar->m_extents;
            barSize.y *= 0.25f;
            m_widgets.m_goalBar->SetExtents(&barSize);

            m_widgets.m_role =
                static_cast<TextWidget*>(m_widgets.m_layout->AddWidget("RoleText", WT_TEXT, -1));
            if (m_widgets.m_role != 0) {
                m_widgets.m_role->SetFont("sbtallytitle.fon");
                int role = g_gameData->GetProfile()->m_groupIndex;
                if (role < 0 || role > 7) {
                    role = 0;
                }
                m_widgets.m_role->SetTextId(g_roleTextIds[role]);
                m_widgets.m_role->SetPosRelativeToParent(true, true);
                m_widgets.m_role->SetParentAnchor(0.5f, 0.0f);
                m_widgets.m_role->m_justify = JT_MIDDLE_RIGHT;
                m_widgets.m_role->m_useLayout = false;
                m_widgets.m_role->SetPosition(0.0f, -0.025f, 0.0f, 3);
                m_widgets.m_role->Init();
                m_widgets.m_role->Update(0.0f);
                m_widgets.m_role->SetVisible(false);
                m_widgets.m_goalBar->AttachChild(m_widgets.m_role);
            }

            m_widgets.m_rolePoints =
                static_cast<TextWidget*>(m_widgets.m_layout->AddWidget("RolePoints", WT_TEXT, -1));
            if (m_widgets.m_rolePoints != 0) {
                m_widgets.m_rolePoints->SetFont("sbtallytitle.fon");
                m_widgets.m_rolePoints->SetTextId(g_rolePointsTextIds[medal]);
#if HALF_LENGTH_MINIGAMES
                // The string names the original's points
                ReplaceNumber(m_widgets.m_rolePoints, static_cast<int>(sum + 0.5f));
#endif
                m_widgets.m_rolePoints->SetPosRelativeToParent(true, true);
                m_widgets.m_rolePoints->SetParentAnchor(0.5f, 0.0f);
                m_widgets.m_rolePoints->m_justify = JT_MIDDLE_LEFT;
                m_widgets.m_rolePoints->m_useLayout = false;
                m_widgets.m_rolePoints->SetPosition(0.0f, -0.025f, 0.0f, 3);
                m_widgets.m_rolePoints->Init();
                m_widgets.m_rolePoints->Update(0.0f);
                m_widgets.m_rolePoints->SetVisible(false);
                m_widgets.m_goalBar->AttachChild(m_widgets.m_rolePoints);
            }
        }
    }

    for (int i = 0; i < ARRAY_SIZE(m_widgets.m_columns); i++) {
        PlayerRecord* player = g_gameData->GetProfile()->GetPlayer(i);
        const char* character = player->m_name;
        if (player != 0) {
            Widget* column = m_widgets.m_layout->AddWidget(
                String("parent_") + player->m_name, 4, -1);
            const Vector2& board = m_widgets.m_board->m_extents;
            const Vector2& title = m_widgets.m_title->m_extents;
            Vector2 columnSize;
            float height = 0.9f * (board.y - title.y);
            columnSize.x = 0.2175f * board.x;
            columnSize.y = height;
            column->SetExtents(&columnSize);
            column->SetPosRelativeToParent(true, true);
            column->m_justify = JT_TOP_LEFT;
            column->m_useLayout = false;
            column->SetPosition(0.0f, 0.0f, 0.0f, 3);
            column->SetParentAnchor(0.2175f * i + 0.07f, 0.05f + title.y / board.y);
            m_widgets.m_board->AttachChild(column);

            TextWidget* name = static_cast<TextWidget*>(m_widgets.m_layout->AddWidget(
                String("name_") + player->m_name, 0, -1));
            CharacterInfo* info = GetCharacter(GetCharacterIndex(player->m_name));
            if (info != 0) {
                name->SetTextId(info->m_nameTextId);
            }
            name->SetFont("sbtallyname.fon");
            name->m_justify = JT_MIDDLE_CENTER;
            name->SetPosRelativeToParent(true, true);
            name->m_useLayout = false;
            name->SetPosition(0.0f, 0.0f, 0.0f, 3);
            name->SetParentAnchor(0.5f, 0.9f);
            column->AttachChild(name);

            TextureWidget* bar1 = static_cast<TextureWidget*>(m_widgets.m_layout->AddWidget(
                String("progress_") + player->m_name, 1, -1));
            bar1->SetTexture("tx8_hud_tallystars");
            bar1->SetTextureUV(s_barUv[0], s_barUv[1], s_barUv[2], s_barUv[3],
                               0.0f, 3);
            Vector2 size1;
            bar1->m_addressMode = 0;
            size1.x = 0.1375f;
            size1.y = 0.0f;
            bar1->SetExtents(&size1);
            bar1->m_justify = JT_BOTTOM_CENTER;
            bar1->SetPosRelativeToParent(true, true);
            bar1->m_useLayout = false;
            bar1->SetPosition(0.0f, 0.0f, 0.0f, 3);
            bar1->SetParentAnchor(0.5f, 0.84f);
            column->AttachChild(bar1);

            TextureWidget* bar2 = static_cast<TextureWidget*>(m_widgets.m_layout->AddWidget(
                String("progress_") + player->m_name, 1, -1));
            bar2->SetTexture("tx8_hud_tally_game2");
            bar2->SetTextureUV(s_barUv[0], s_barUv[1], s_barUv[2], s_barUv[3],
                               0.0f, 3);
            Vector2 size2;
            bar2->m_addressMode = 0;
            size2.x = 0.1375f;
            size2.y = 0.0f;
            bar2->SetExtents(&size2);
            bar2->m_justify = JT_BOTTOM_CENTER;
            bar2->SetPosRelativeToParent(true, true);
            bar2->m_useLayout = false;
            bar2->SetPosition(0.0f, 0.0f, 0.0f, 3);
            bar2->SetParentAnchor(0.5f, 0.0f);
            bar1->AttachChild(bar2);

            TextureWidget* bar3 = static_cast<TextureWidget*>(m_widgets.m_layout->AddWidget(
                String("progress_") + player->m_name, 1, -1));
            bar3->SetTexture("tx8_hud_tally_game3");
            bar3->SetTextureUV(s_barUv[0], s_barUv[1], s_barUv[2], s_barUv[3],
                               0.0f, 3);
            Vector2 size3;
            bar3->m_addressMode = 0;
            size3.x = 0.1375f;
            size3.y = 0.0f;
            bar3->SetExtents(&size3);
            bar3->m_justify = JT_BOTTOM_CENTER;
            bar3->SetPosRelativeToParent(true, true);
            bar3->m_useLayout = false;
            bar3->SetPosition(0.0f, 0.0f, 0.0f, 3);
            bar3->SetParentAnchor(0.5f, 0.0f);
            bar2->AttachChild(bar3);

            TextWidget* score = static_cast<TextWidget*>(m_widgets.m_layout->AddWidget(
                String("score_") + player->m_name, 0, -1));
            score->SetFont("sbtallytitle.fon");
            SetWidgetColor(score, 0xFF, 0xFF, 0, 0);
            score->SetText("0");
            score->m_justify = JT_BOTTOM_CENTER;
            score->SetPosRelativeToParent(true, true);
            score->m_useLayout = false;
            score->SetPosition(0.0f, 0.0f, 0.0f, 3);
            score->SetParentAnchor(0.5f, 0.0f);
            bar3->AttachChild(score);

            TextureWidget* head = static_cast<TextureWidget*>(m_widgets.m_layout->AddWidget(
                String("head_") + player->m_name, 1, -1));
            head->SetTexture(FindHeadTexture(character));
            head->SetTextureUV(g_headUvs[1][0], g_headUvs[1][1], g_headUvs[1][2],
                               g_headUvs[1][3], 0.0f, 3);
            head->SetDimensions(96.0f, 96.0f);
            head->m_justify = JT_BOTTOM_CENTER;
            head->SetPosRelativeToParent(true, true);
            head->m_useLayout = false;
            head->SetPosition(0.0f, 0.0f, 0.0f, 3);
            head->SetParentAnchor(0.5f, 0.3f);
            score->AttachChild(head);

            m_widgets.m_columns[i].m_column = column;
            m_widgets.m_columns[i].m_bars[0] = bar1;
            m_widgets.m_columns[i].m_bars[1] = bar2;
            m_widgets.m_columns[i].m_bars[2] = bar3;
            m_widgets.m_columns[i].m_name = name;
            m_widgets.m_columns[i].m_score = score;
            m_widgets.m_columns[i].m_head = head;
        }
    }

    m_widgets.m_unlockMessage =
        static_cast<TextWidget*>(m_widgets.m_layout->AddWidget("UnlockMessage", WT_TEXT, -1));
    m_widgets.m_unlockMessage->SetFont("sbtallyscore.fon");
    m_widgets.m_unlockMessage->SetTextId("999-402");
    m_widgets.m_unlockMessage->SetPosRelativeToParent(true, true);
    m_widgets.m_unlockMessage->SetParentAnchor(0.5f, 0.5f);
    m_widgets.m_unlockMessage->m_justify = JT_MIDDLE_CENTER;
    m_widgets.m_unlockMessage->m_useLayout = false;
    m_widgets.m_unlockMessage->SetPosition(0.0f, 0.0f, 0.0f, 3);
    m_widgets.m_unlockMessage->Init();
    m_widgets.m_unlockMessage->Update(0.0f);
    m_widgets.m_board->AttachChild(m_widgets.m_unlockMessage);

    m_widgets.m_tieMessage =
        static_cast<TextWidget*>(m_widgets.m_layout->AddWidget("TallyTieMessage", WT_TEXT, -1));
    m_widgets.m_tieMessage->SetFont("sbtallyscore.fon");
    m_widgets.m_tieMessage->SetTextId("999-399");
    m_widgets.m_tieMessage->SetPosRelativeToParent(true, true);
    m_widgets.m_tieMessage->SetParentAnchor(0.5f, 0.6f);
    m_widgets.m_tieMessage->m_justify = JT_MIDDLE_CENTER;
    m_widgets.m_tieMessage->m_useLayout = false;
    m_widgets.m_tieMessage->SetPosition(0.0f, 0.0f, 0.0f, 3);
    m_widgets.m_tieMessage->BringToFront();
    m_widgets.m_tieMessage->Init();
    m_widgets.m_tieMessage->Update(0.0f);
    m_widgets.m_board->AttachChild(m_widgets.m_tieMessage);

    m_widgets.m_layout->Init();
    m_widgets.m_unlockMessage->SetVisible(false);
    m_widgets.m_tieMessage->SetVisible(false);
    CreateSaveScreens();
    if (g_gameData->m_profileType == 1) {
        CreateWinner();
    }
    if (g_gameData->m_profileType != 0) {
        CreateMenu();
        CreateUnlockScreen();
    }
    return true;
}

// 0x8025BC54
bool SBTallyModule::CountUp(float a_dt, float a_max, float a_first, float a_second,
                            float a_third, int a_column, bool a_skip) {
    float firstTwo = a_first + a_second;
    float total = a_third + firstTwo;
    if (m_widgets.m_columns[a_column].m_shownScore < total && !a_skip) {
        m_widgets.m_columns[a_column].m_shownScore += a_dt * (a_max / 2.0f);
    }
    if (m_widgets.m_columns[a_column].m_shownScore > total || a_skip) {
        m_widgets.m_columns[a_column].m_shownScore = total;
    }
    String text;
    text.Format("%d", (int)m_widgets.m_columns[a_column].m_shownScore);
    m_widgets.m_columns[a_column].m_score->SetText(text);
    float height = 0.55f * m_widgets.m_columns[a_column].m_column->m_extents.y;
    for (int i = 0; i < ARRAY_SIZE(m_widgets.m_columns[a_column].m_bars); i++) {
        float fraction = 0.0f;
        if (a_max > 1e-6f) {
            if (i == 0) {
                if (a_first > 1e-6f) {
                    if (m_widgets.m_columns[a_column].m_shownScore >= a_first) {
                        fraction = a_first / a_max;
                    } else {
                        fraction = m_widgets.m_columns[a_column].m_shownScore / a_max;
                    }
                }
            } else if (i == 1) {
                if (a_second > 1e-6f) {
                    if (m_widgets.m_columns[a_column].m_shownScore >= firstTwo) {
                        fraction = a_second / a_max;
                    } else if (m_widgets.m_columns[a_column].m_shownScore >= a_first) {
                        fraction = (m_widgets.m_columns[a_column].m_shownScore - a_first) / a_max;
                    }
                }
            } else if (a_third > 1e-6f) {
                if (m_widgets.m_columns[a_column].m_shownScore >= total) {
                    fraction = a_third / a_max;
                } else if (m_widgets.m_columns[a_column].m_shownScore >= firstTwo) {
                    fraction = (m_widgets.m_columns[a_column].m_shownScore - a_first - a_second) / a_max;
                }
            }
        }
        float uvTop = Lerp(s_barUv[3], s_barUv[1], fraction);
        Vector2 size;
        size.x = 0.25f * height;
        size.y = height * fraction;
        m_widgets.m_columns[a_column].m_bars[i]->SetExtents(&size);
        m_widgets.m_columns[a_column].m_bars[i]->SetTextureUV(s_barUv[0], uvTop, s_barUv[2],
                                                              s_barUv[3], 0.0f, 3);
        m_widgets.m_columns[a_column].m_bars[i]->SetAlpha(fraction > 0.0f ? 1.0f : 0.0f, 0.0f);
    }
    if (m_widgets.m_columns[a_column].m_shownScore >= total) {
        if (!m_widgets.m_columns[a_column].m_isPlaceShown) {
            m_widgets.m_columns[a_column].m_isPlaceShown = true;
            int medal = m_widgets.m_columns[a_column].m_place;
            m_widgets.m_columns[a_column].m_head->SetTextureUV(g_headUvs[medal][0], g_headUvs[medal][1],
                                                               g_headUvs[medal][2], g_headUvs[medal][3], 0.0f, 3);
            m_widgets.m_columns[a_column].m_head->SetScale(1.0f, 1.0f, 0.0f, 3);
            m_widgets.m_columns[a_column].m_head->SetWobble(0.8f, 1.4f, 0.2f, 0.0f);
            m_widgets.m_columns[a_column].m_head->StopWobble(1.0f);
        }
        return false;
    }
    return true;
}

// 0x8025C038
bool SBTallyModule::Update(float a_dt) {
    m_timer -= a_dt;
    Module* level = m_list->GetModule("Level");
    if (!level->m_updateEnabled) {
        static_cast<LevelModule*>(level)->m_world->m_sounds->Update(a_dt);
    }
    int i;
    if (m_state == STATE_START) {
        if (g_screenFx->IsPlaying()) {
            return true;
        }
        m_isAudition = IsAudition();
        if (m_isTieBreakOver && g_gameData->m_profileType == 0) {
            StartSave();
        } else if (m_isTieBreakOver && g_gameData->m_profileType == 1 && !m_isAudition) {
            SetState(STATE_WINNER);
        } else {
            SetState(STATE_COUNT_GAME);
            m_timer = 1.0f;
            ResetForGame();
            StartCountSound();
        }
    } else if (m_state == STATE_COUNT_GAME) {
        float max = 0.0f;
        if (m_timer > max) {
            return true;
        }
        max = FindBestScore();
        for (i = 0; i < 4; i++) {
            Gamepad* pad = g_input->GetPad(i, INPUT_ALL);
            if (pad != 0 && !m_isSkipping && pad->JustPressed(MENU_SELECT)) {
                m_isSkipping = true;
                break;
            }
        }
        int done = 0;
        for (int j = 0; j < 4; j++) {
            PlayerRecord* player = g_gameData->GetProfile()->GetPlayer(j);
            if (player != 0 &&
                !CountUp(a_dt, max, player->m_lastScore, 0.0f, 0.0f, j, m_isSkipping)) {
                done++;
            }
        }
        if (!m_isCounted && done == 4) {
            m_isCounted = true;
            m_isSkipping = false;
            StopCountSound(true, false);
            PlayWinnerLine();
        }
        if (m_isCounted && m_isSkipping) {
            SetState(STATE_COUNT_DONE);
            m_timer = 0.0f;
            m_isSkipping = false;
            m_isCounted = false;
        }
    } else if (m_state == STATE_COUNT_DONE) {
        if (g_gameData->m_profileType == 2) {
            StartSave();
            return true;
        }
        if (static_cast<SBLevel*>(g_world)->m_isScoringDisabled) {
            LeaveFor(static_cast<LevelScreenBase*>(m_list)->m_sceneIndex);
            return true;
        }
        SetState(STATE_COUNT_TOTALS);
        m_timer = 1.0f;
        m_isSkipping = false;
        m_isCounted = false;
        ResetForTotals();
        StartCountSound();
    } else if (m_state == STATE_COUNT_TOTALS) {
        if (m_step == 0) {
            if (m_timer > 0.0f) {
                return true;
            }
            if (g_gameData->m_profileType == 0) {
                m_step = 1;
                m_timer = 1.5f;
            } else {
                m_step = 2;
            }
        } else if (m_step == 1 && m_timer < 0.0f) {
            m_step = 2;
            if (m_widgets.m_role != 0) {
                m_widgets.m_role->StopFlash(false);
            }
            if (m_widgets.m_rolePoints != 0) {
                m_widgets.m_rolePoints->StopFlash(false);
            }
        }
        float max = GetGoalMaxScore();
        int oldLock = g_menuNav.m_inputLock;
        g_menuNav.m_inputLock = INPUT_ALL;
        g_menuNav.m_isEnabled = true;
        if (g_menuNav.IsBitSet(MENU_BACK)) {
            m_timer = 0.0f;
            m_isSkipping = false;
            m_isCounted = false;
            if (m_widgets.m_role != 0) {
                m_widgets.m_role->StopFlash(false);
            }
            if (m_widgets.m_rolePoints != 0) {
                m_widgets.m_rolePoints->StopFlash(false);
            }
            SetState(STATE_START);
            g_menuNav.m_inputLock = oldLock;
            return true;
        }
        if (g_menuNav.IsBitSet(MENU_SELECT)) {
            m_isSkipping = true;
            if (m_widgets.m_role != 0) {
                m_widgets.m_role->StopFlash(false);
            }
            if (m_widgets.m_rolePoints != 0) {
                m_widgets.m_rolePoints->StopFlash(false);
            }
        }
        g_menuNav.m_inputLock = oldLock;
        int done = 0;
        if (m_step == 2 || m_isSkipping) {
            for (int i = 0; i < 4; i++) {
                PlayerRecord* player = g_gameData->GetProfile()->GetPlayer(i);
                if (player != 0) {
                    float first, second, third;
                    GetScores(player, &first, &second, &third);
                    if (!CountUp(a_dt, max, first, second, third, i, m_isSkipping)) {
                        done++;
                    }
                }
            }
        }
        if (!m_isCounted && done == 4) {
            m_isCounted = true;
            m_isSkipping = false;
            m_isTied = false;
            if (g_gameData->m_profileType == 0) {
                String name;
                if (g_gameData->GetGroupWinner(&name) &&
                    g_gameData->GetProfile()->IsLastGameOfGroup() &&
                    g_gameData->GetProfile()->GetTieBreakerGame() != -1) {
                    m_isTied = true;
                }
            } else if (g_gameData->m_profileType == 1 && g_gameData->GetProfile()->IsLastGameOfGroup() &&
                       g_gameData->GetProfile()->GetTieBreakerGame() != -1) {
                m_isTied = true;
            }
            if (m_isTied && m_widgets.m_tieMessage != 0) {
                m_widgets.m_tieMessage->SetParentAnchor(0.5f, 0.6f);
                m_widgets.m_tieMessage->SetVisible(true);
                m_widgets.m_tieMessage->SetFlash(0.5f);
            }
            StopCountSound(true, true);
        }
        if (m_isCounted && m_isSkipping) {
            m_timer = 0.0f;
            m_isSkipping = false;
            m_isCounted = false;
            StartSave();
            return true;
        }
    } else if (m_state == STATE_SAVE) {
        UpdateSave(a_dt);
    } else if (m_state == STATE_UNLOCK) {
        UpdateUnlockScreen(a_dt);
    } else if (m_state == STATE_WINNER) {
        UpdateWinner(a_dt);
    } else if (m_state == STATE_MENU) {
        UpdateMenu(a_dt);
    }
    return true;
}

// 0x8025C974
void SBTallyModule::SetState(int a_state) {
    switch (a_state) {
    case STATE_SAVE: {
        StopCountSound(false, false);
        SBHUDisplayModule* hud = m_hud;
        hud->SetActiveLayout(m_saveBackground->m_name);
        hud->m_overlay->SetOverlayStyle(OT_NONE);
        m_saveBackground->SetFade(0.0f, 0.0f);
        SBFSMDisplayModule* save = GetFSMDisplay();
        if (save != 0) {
            SetFSMDisplayLayout(m_saveScreen);
            save->m_isOverHUD = true;
            m_saveState = 1;
            ShowSaveIcon(true);
        }
        ShowSaveMenu(static_cast<LevelScreenBase*>(m_list)->m_sceneIndex);
        m_isSaving = true;
        m_isFadingIn = true;
        if (m_widgets.m_unlockMessage != 0) {
            m_widgets.m_unlockMessage->StopFlash(false);
        }
        if (m_widgets.m_tieMessage != 0) {
            m_widgets.m_tieMessage->StopFlash(false);
        }
        DecideNext();
        break;
    }
    case STATE_UNLOCK:
        m_hud->m_overlay->SetOverlayStyle(OT_ACCEPT);
        m_isUnlockScreenNew = true;
        if (m_widgets.m_unlockMessage != 0) {
            m_widgets.m_unlockMessage->StopFlash(false);
        }
        if (m_widgets.m_tieMessage != 0) {
            m_widgets.m_tieMessage->StopFlash(false);
        }
        break;
    case STATE_MENU:
        m_hud->m_overlay->SetOverlayStyle(OT_BROWSE_ACCEPT);
        m_isMenuNew = true;
        if (m_widgets.m_unlockMessage != 0) {
            m_widgets.m_unlockMessage->StopFlash(false);
        }
        if (m_widgets.m_tieMessage != 0) {
            m_widgets.m_tieMessage->StopFlash(false);
        }
        break;
    case STATE_WINNER:
        m_isWinnerNew = true;
        break;
    case STATE_LEAVE: {
        Viewport* fade = g_viewportManager->m_sky;
        RwRGBAReal black;
        black.red = 0.0f;
        black.green = 0.0f;
        black.blue = 0.0f;
        black.alpha = 1.0f;
        FadeViewportTo(fade, 0.0f, &black, 0);
        break;
    }
    }
    switch (m_state) {
    case STATE_SAVE:
        m_hud->SetActiveLayout(m_widgets.m_layout->m_name);
        m_saveBackground->fn_vt14(false);
        break;
    case STATE_MENU:
        m_hud->SetActiveLayout(m_widgets.m_layout->m_name);
        m_menuBackground->fn_vt14(false);
        m_hud->m_topLayout = 0;
        m_menuScreen->fn_vt14(false);
        break;
    case STATE_UNLOCK:
        m_hud->SetActiveLayout(m_widgets.m_layout->m_name);
        m_unlockBackground->fn_vt14(false);
        m_hud->m_topLayout = 0;
        m_unlockScreen->fn_vt14(false);
        if (m_unlockTitle != 0) {
            m_unlockTitle->SetVisible(false);
        }
        if (m_unlockText != 0) {
            m_unlockText->SetVisible(false);
        }
        break;
    }
    m_state = a_state;
}

// 0x8025CCD0
void SBTallyModule::AwardHermitRole() {
    if (g_gameData->m_profileType == 0) {
        if (g_gameData->m_profiles[g_gameData->m_profileType].IsLastGame()) {
            int best = 0;
            int winner = 0;
            for (int i = 0; i < 4; i++) {
                PlayerRecord* player = g_gameData->GetProfile()->GetPlayer(i);
                if (player != 0) {
                    int score = (int)player->GetTotalScore();
                    if (score >= best) {
                        best = score;
                        winner = i;
                    }
                }
            }
            SBLevel* level = static_cast<SBLevel*>(g_world);
            if (level != 0) {
                level->SetCharacterInRole("talentscout", "hermit",
                                          g_gameData->GetProfile()->GetPlayer(winner)->m_name);
                if (g_gameData->m_unlocks.m_playThruType == 0) {
                    g_gameData->m_unlocks.UnlockGame(GetMiniGameIndex(g_bronzeUnlockGame));
                    level->SetCharacterInRole("bronze", "hermit",
                                              g_gameData->GetProfile()->GetPlayer(winner)->m_name);
                } else if (g_gameData->m_unlocks.m_playThruType == 1) {
                    g_gameData->m_unlocks.UnlockGame(GetMiniGameIndex(g_silverUnlockGame));
                    level->SetCharacterInRole("silver", "hermit",
                                              g_gameData->GetProfile()->GetPlayer(winner)->m_name);
                } else {
                    g_gameData->m_unlocks.UnlockGame(GetMiniGameIndex(g_goldUnlockGame));
                    level->SetCharacterInRole("gold", "hermit",
                                              g_gameData->GetProfile()->GetPlayer(winner)->m_name);
                }
            }
        }
    }
}

// 0x8025D060
// Fades the save's screens in, then waits for the save to finish
void SBTallyModule::UpdateSave(float a_dt) {
    if (m_isFadingIn) {
        float alpha = m_saveBackground->m_fade;
        m_saveScreen->SetFade(alpha, 0.0f);
        if (alpha < 1.0f) {
            return;
        }
        m_isFadingIn = false;
    } else if (m_saveScreen->m_fade < 1.0f) {
        return;
    }
    if (m_isSaving) {
        int state = GetFSMDisplay()->m_state;
        if (state == SBFSMDisplayModule::STATE_DONE) {
            m_isSaving = false;
            m_saveState = 2;
            ShowSaveIcon(false);
            GoToNext();
        }
        UpdateSaveIcon(a_dt);
    }
}

// The memory card's screens
static inline MenuFSM* GetMemCardFSM() { return g_memCardFSM; }

// 0x8025D14C
void SBTallyModule::UpdateSaveIcon(float a_dt) {
    MenuFSM* memCard = GetMemCardFSM();
    if (memCard->IsDone()) {
        AnimatedTextureWidget* icon =
            static_cast<AnimatedTextureWidget*>(m_saveBackground->GetWidget(s_saveIcon));
        if (icon != 0 && icon->m_frame < 2) {
            icon->ShowStep(2);
            icon->SetVisible(true);
        }
    } else if (memCard->IsSaving()) {
        m_saveTime += a_dt;
        SetSaveIconFrame(m_saveTime);
        m_busyTime = 0.0f;
    } else if (memCard->IsBusy()) {
        m_busyTime += a_dt;
        Widget* icon = m_saveBackground->GetWidget(s_saveIcon);
        if (icon != 0) {
            if ((float)fmod(m_busyTime, 0.8f) > 0.4f) {
                icon->SetVisible(false);
            } else {
                icon->SetVisible(true);
            }
        }
    }
}

// 0x8025D30C
bool SBTallyModule::CreateSaveScreens() {
    m_saveBackground = m_hud->AddLayout(s_saveBackground, String::EmptyString());
    m_saveBackground->m_enterTransition = 1;
    m_saveBackground->m_exitTransition = 0;
    ADD_GREEN_SCREEN(m_saveBackground, "ConfirmSaveBackground_%d")
    m_saveScreen = m_hud->AddLayout(s_saveLayout, String::EmptyString());
    m_saveScreen->m_displayModule = m_hud;
    m_saveScreen->m_justify = JT_MIDDLE_CENTER;
    m_saveScreen->Init();
    return true;
}

// 0x8025D5E0
void SBTallyModule::ShowSaveIcon(bool a_show) {
    DisplayLayout* screen = m_saveBackground;
    if (m_isSaveIconMade) {
        Widget* icon = screen->GetWidget(s_saveIcon);
        if (icon != 0) {
            icon->SetVisible(a_show);
        }
    } else if (a_show) {
        m_isSaveIconMade = true;
        AnimatedTextureWidget* icon =
            static_cast<AnimatedTextureWidget*>(screen->AddWidget(s_saveIcon, WT_ANIMATED_TEXTURE, -1));
        icon->m_cellSize = 64.0f;
        icon->m_defaultCycleTime = 0.5f;
        icon->SetPausedState(true);
        icon->ShowStep(0);
        icon->SetTexture(s_loadAnim);
        icon->SetPosition(1.0f, 1.0f, 0.0f, 3);
        icon->SetDimensions(256.0f, 128.0f);
        icon->m_justify = JT_BOTTOM_RIGHT;
        icon->m_useLayout = false;
        icon->m_enabledState = 1;
    }
}

// 0x8025D74C
// Frames 0 to 5 play once, then 2 to 5 repeat
void SBTallyModule::SetSaveIconFrame(float a_time) {
    DisplayLayout* page = m_saveBackground;
    AnimatedTextureWidget* icon = static_cast<AnimatedTextureWidget*>(page->GetWidget(s_saveIcon));
    if (icon != 0) {
        int frame = (int)(a_time / 0.35f);
        if (frame >= 6) {
            frame = 2 + (frame - 6) % 4;
        }
        icon->ShowStep(frame);
        icon->SetVisible(true);
    }
}

// 0x8025D818
void SBTallyModule::UpdateMenu(float a_dt) {
    if (m_isMenuNew) {
        m_isMenuNew = false;
        m_hud->SetActiveLayout(m_menuBackground->m_name);
        m_hud->m_topLayout = m_menuScreen;
    } else {
        int oldLock = g_menuNav.m_inputLock;
        g_menuNav.m_isEnabled = true;
        g_menuNav.m_inputLock = INPUT_UNK1000000;
        if (g_menuNav.IsBitSet(MENU_DOWN)) {
            m_menu.m_tree->TakeBranch(3);
        } else if (g_menuNav.IsBitSet(MENU_UP)) {
            m_menu.m_tree->TakeBranch(2);
        } else if (g_menuNav.IsBitSet(MENU_SELECT)) {
            m_menu.m_tree->Confirm();
        }
        g_menuNav.m_inputLock = oldLock;
    }
}

// 0x8025D948
bool SBTallyModule::CreateMenu() {
    m_menuBackground = m_hud->AddLayout("PostGameMenuBackground", String::EmptyString());
    ADD_GREEN_SCREEN(m_menuBackground, "PostGameMenuBackground_%d")
    m_menuScreen = m_hud->AddLayout("PostGameMenuLayout", String::EmptyString());
    if (m_menuScreen == 0) {
        return false;
    }
    m_menuScreen->m_displayModule = m_hud;
    m_menuScreen->m_justify = JT_MIDDLE_CENTER;
    m_menu.m_tree = static_cast<MenuTreeWidget*>(m_menuScreen->AddWidget("PostGameMenuMenu", WT_MENU_TREE, -1));
    for (int i = 0; i < ARRAY_SIZE(m_menu.m_items); i++) {
        String name;
        name.Format("PGM_%d", i);
        TextWidget* item =
            static_cast<TextWidget*>(m_menuScreen->AddWidget(name, WT_TEXT, -1));
        item->SetFont(s_menuFont);
        if (g_gameData->m_profileType == 1) {
            item->SetTextId(g_tournamentMenuTextIds[i]);
        } else {
            item->SetTextId(g_menuTextIds[i]);
        }
        item->m_justify = JT_MIDDLE_CENTER;
        m_menu.m_tree->FindOrAddState(item);
        m_menu.m_tree->SetOnEnter(item, MenuCallback(DefaultOnWidgetFocus, item));
        m_menu.m_tree->SetOnLeave(item, MenuCallback(DefaultOnWidgetLoseFocus, item));
        m_menu.m_items[i] = item;
    }
    LinkMenuItems(m_menu.m_tree, m_menu.m_items, ARRAY_SIZE(m_menu.m_items));
    m_menuScreen->Init();
    m_menu.m_tree->CallAllOnLeave();
    m_menu.m_tree->GoTo(m_menu.m_items[MENU_PLAY_AGAIN]);
    m_menu.m_tree->SetOnConfirm(m_menu.m_items[MENU_PLAY_AGAIN], MenuCallback(OnMenuPlayAgain, this));
    m_menu.m_tree->SetOnConfirm(m_menu.m_items[MENU_CHOOSE_ANOTHER], MenuCallback(OnMenuChooseAnother, this));
    m_menu.m_tree->SetOnConfirm(m_menu.m_items[MENU_EXIT], MenuCallback(OnMenuExit, this));
    return true;
}

// 0x8025DE58
void SBTallyModule::UpdateUnlockScreen(float a_dt) {
    if (m_isUnlockScreenNew) {
        m_isUnlockScreenNew = false;
        m_hud->SetActiveLayout(m_unlockBackground->m_name);
        m_hud->m_topLayout = m_unlockScreen;
        if (m_unlockTitle != 0) {
            m_unlockTitle->SetVisible(true);
        }
        if (m_unlockText != 0) {
            m_unlockText->SetVisible(true);
        }
    } else {
        for (int i = 0; i < 4; i++) {
            Gamepad* pad = g_input->GetPad(i, INPUT_ALL);
            if (pad != 0 && pad->JustPressed(MENU_SELECT)) {
                m_showsUnlockScreen = false;
                GoToNext();
            }
        }
    }
}

// 0x8025DF98
bool SBTallyModule::CreateUnlockScreen() {
    m_unlockBackground = m_hud->AddLayout("UnlockScreenBackground", String::EmptyString());
    ADD_GREEN_SCREEN(m_unlockBackground, "UnlockScreenBackground%d")
    m_unlockScreen = m_hud->AddLayout("UnlockScreenLayout", String::EmptyString());
    if (m_unlockScreen == 0) {
        return false;
    }
    m_unlockScreen->m_displayModule = m_hud;
    m_unlockScreen->m_justify = JT_MIDDLE_CENTER;

    m_unlockTitle = static_cast<TextWidget*>(m_unlockScreen->AddWidget("UnlockTitle", WT_TEXT, -1));
    m_unlockTitle->SetFont("sbParagraph.fon");
    m_unlockTitle->SetTextId("999-406");
    m_unlockTitle->m_justify = JT_MIDDLE_CENTER;
    m_unlockTitle->m_useLayout = false;
    m_unlockTitle->SetPosition(0.5f, 0.25f, 0.0f, 3);
    SetWidgetColor(m_unlockTitle, 0xFF, 0xF2, 0, 0);
    m_unlockTitle->m_style = 4;
    m_unlockTitle->SetScale(1.2f, 1.2f, 0.0f, 3);
    m_unlockTitle->Init();
    m_unlockTitle->Update(0.0f);
    m_unlockTitle->SetVisible(false);

    m_unlockText = static_cast<TextWidget*>(m_unlockScreen->AddWidget("UnlockText", WT_TEXT, -1));
    m_unlockText->SetFont("sbParagraph.fon");
    m_unlockText->SetTextId("999-407");
    m_unlockText->m_justify = JT_MIDDLE_CENTER;
    m_unlockText->m_useLayout = false;
    m_unlockText->SetPosition(0.5f, 0.7f, 0.0f, 3);
    SetWidgetColor(m_unlockText, 0xFF, 0xF2, 0, 0);
    m_unlockText->m_style = 4;
    m_unlockText->SetScale(1.2f, 1.2f, 0.0f, 3);
    m_unlockText->Init();
    m_unlockText->Update(0.0f);
    m_unlockText->SetVisible(false);

    m_unlockScreen->Init();
    return true;
}

// 0x8025E548
void SBTallyModule::UpdateWinner(float a_dt) {
    if (m_isWinnerNew) {
        ResetForWinner();
        m_isWinnerNew = false;
        m_hud->m_overlay->SetOverlayStyle(OT_CONTINUE);
        int best = 0;
        String winner("");
        if (m_isTieBreakOver && !m_isAudition) {
            m_tieBreakWinner.ToLower();
            if (strcmp(m_tieBreakWinner.CStr(), "bob") == 0) {
                winner = "SpongeBob";
            } else if (strcmp(m_tieBreakWinner.CStr(), "squid") == 0) {
                winner = "Squidward";
            } else if (strcmp(m_tieBreakWinner.CStr(), "plank") == 0) {
                winner = "Plankton";
            } else if (strcmp(m_tieBreakWinner.CStr(), "pat") == 0) {
                winner = "Patrick";
            } else if (strcmp(m_tieBreakWinner.CStr(), "sandy") == 0) {
                winner = "Sandy";
            } else if (strcmp(m_tieBreakWinner.CStr(), "krabs") == 0) {
                winner = "Krabs";
            }
        } else {
            for (int i = 0; i < 4; i++) {
                PlayerRecord* player = g_gameData->GetProfile()->GetPlayer(i);
                if (player != 0) {
                    float first, second, third;
                    int score = (int)GetScores(player, &first, &second, &third);
                    if (score >= best) {
                        winner = player->m_name;
                        best = score;
                    }
                }
            }
        }
        CharacterInfo* info = GetCharacter(GetCharacterIndex(winner.CStr()));
        if (info != 0) {
            m_widgets.m_winnerName->SetTextId(info->m_nameTextId);
        }
        m_widgets.m_winnerName->SetFlash(0.5f);
        m_widgets.m_winnerMessage->SetFlash(0.5f);
        m_widgets.m_winnerHead->SetTexture(FindHeadTexture(winner.CStr()));
        m_widgets.m_winnerHead->SetTextureUV(g_headUvs[0][0], g_headUvs[0][1], g_headUvs[0][2],
                                             g_headUvs[0][3], 0.0f, 3);
        m_widgets.m_winnerHead->SetVisible(true);
        m_widgets.m_winnerHead->SetThrob(1.0f, 1.3f, 0.4f, 0.0f);
        if (m_widgets.m_confetti == 0) {
            m_widgets.m_confetti = g_screenFx->ScreenFxCreate(s_confetti);
        }
        if (m_widgets.m_confetti != 0) {
            m_widgets.m_confetti->Play();
        }
        m_winner = winner.CStr();
        PlayWinnerLine();
    } else {
        for (int i = 0; i < 4; i++) {
            Gamepad* pad = g_input->GetPad(i, INPUT_ALL);
            if (pad != 0 && pad->JustPressed(MENU_SELECT)) {
                if (m_widgets.m_confetti != 0) {
                    Destroy(m_widgets.m_confetti);
                    m_widgets.m_confetti = 0;
                }
                SetState(STATE_MENU);
                return;
            }
        }
    }
}

// 0x8025E9E0
bool SBTallyModule::CreateWinner() {
    m_widgets.m_winnerName =
        static_cast<TextWidget*>(m_widgets.m_layout->AddWidget("WinnerName", WT_TEXT, -1));
    m_widgets.m_winnerName->SetFont("sbtallytitle.fon");
    m_widgets.m_winnerName->SetPosRelativeToParent(true, true);
    m_widgets.m_winnerName->SetParentAnchor(0.5f, 0.2f);
    m_widgets.m_winnerName->m_justify = JT_TOP_CENTER;
    m_widgets.m_winnerName->m_useLayout = false;
    m_widgets.m_winnerName->SetPosition(0.0f, 0.0f, 0.0f, 3);
    m_widgets.m_winnerName->Init();
    m_widgets.m_winnerName->Update(0.0f);
    m_widgets.m_board->AttachChild(m_widgets.m_winnerName);
    m_widgets.m_winnerName->SetVisible(false);

    m_widgets.m_winnerMessage =
        static_cast<TextWidget*>(m_widgets.m_layout->AddWidget("WinsTournText", WT_TEXT, -1));
    m_widgets.m_winnerMessage->SetFont("sbtallytitle.fon");
    m_widgets.m_winnerMessage->SetTextId("999-405");
    m_widgets.m_winnerMessage->SetPosRelativeToParent(true, true);
    m_widgets.m_winnerMessage->SetParentAnchor(0.5f, 0.3f);
    m_widgets.m_winnerMessage->m_justify = JT_TOP_CENTER;
    m_widgets.m_winnerMessage->m_useLayout = false;
    m_widgets.m_winnerMessage->SetPosition(0.0f, 0.0f, 0.0f, 3);
    m_widgets.m_winnerMessage->Init();
    m_widgets.m_winnerMessage->Update(0.0f);
    m_widgets.m_board->AttachChild(m_widgets.m_winnerMessage);
    m_widgets.m_winnerMessage->SetVisible(false);

    m_widgets.m_winnerHead =
        static_cast<TextureWidget*>(m_widgets.m_layout->AddWidget("WinnerHead", WT_TEXTURE, -1));
    m_widgets.m_winnerHead->SetTexture(g_tallyHeads[0].m_texture);
    m_widgets.m_winnerHead->SetTextureUV(g_headUvs[0][0], g_headUvs[0][1], g_headUvs[0][2],
                                         g_headUvs[0][3], 0.0f, 3);
    m_widgets.m_winnerHead->SetDimensions(96.0f, 96.0f);
    m_widgets.m_winnerHead->m_justify = JT_MIDDLE_CENTER;
    m_widgets.m_winnerHead->SetPosRelativeToParent(true, true);
    m_widgets.m_winnerHead->m_useLayout = false;
    m_widgets.m_winnerHead->SetPosition(0.0f, 0.0f, 0.0f, 3);
    m_widgets.m_winnerHead->SetParentAnchor(0.5f, 0.6f);
    m_widgets.m_winnerHead->Init();
    m_widgets.m_winnerHead->Update(0.0f);
    m_widgets.m_board->AttachChild(m_widgets.m_winnerHead);
    m_widgets.m_winnerHead->SetVisible(false);
    return true;
}

// 0x8025EDB8
SBFSMDisplayModule* SBTallyModule::GetFSMDisplay() const {
    return static_cast<SBFSMDisplayModule*>(m_list->GetModule(g_displayModuleName));
}

// 0x8025EDE0
void SBTallyModule::StartSave() {
    SetState(STATE_SAVE);
}

// 0x8025EE04
void SBTallyModule::GoToNext() {
    int profileType = GetProfileType(g_gameData);
    if (m_showsUnlockScreen && profileType != 0) {
        SetState(STATE_UNLOCK);
        return;
    }
    switch (profileType) {
    case 0:
        if (m_isTieBreakOver) {
            g_frontEndEntryPoint = LimitEntryPoint(4);
            LeaveFor(0);
        } else if (m_isGroupOver) {
            String name;
            if (g_gameData->GetGroupWinner(&name)) {
                int game = g_gameData->GetProfile()->GetTieBreakerGame();
                if (game == -1) {
                    g_frontEndEntryPoint = LimitEntryPoint(4);
                    LeaveFor(0);
                } else {
                    LeaveFor(game);
                }
            } else {
                g_frontEndEntryPoint = LimitEntryPoint(1);
                LeaveFor(0);
            }
        } else {
            LeaveForNext();
        }
        break;
    case 1:
        if (m_isTieBreakOver && !m_isAudition) {
            SetState(STATE_WINNER);
        } else if (m_isGroupOver) {
            int game = g_gameData->GetProfile()->GetTieBreakerGame();
            if (game == -1) {
                SetState(STATE_WINNER);
            } else {
                LeaveFor(game);
            }
        } else {
            LeaveForNext();
        }
        break;
    default:
        SetState(STATE_MENU);
        break;
    }
}

// 0x8025F024
void SBTallyModule::LeaveForNext() {
    SetNextLevel(m_nextScreen);
    SaveGame();
    SetState(STATE_LEAVE);
}

// 0x8025F064
void SBTallyModule::LeaveFor(int a_screen) {
    SetNextLevel(a_screen);
    SaveGame();
    SetState(STATE_LEAVE);
}

// 0x8025F0A4
void SBTallyModule::OnMenuPlayAgain(void* a_data) {
    static_cast<SBTallyModule*>(a_data)->DoMenuChoice(MENU_PLAY_AGAIN);
}

// 0x8025F0C8
void SBTallyModule::OnMenuChooseAnother(void* a_data) {
    static_cast<SBTallyModule*>(a_data)->DoMenuChoice(MENU_CHOOSE_ANOTHER);
}

// 0x8025F0EC
void SBTallyModule::OnMenuExit(void* a_data) {
    static_cast<SBTallyModule*>(a_data)->DoMenuChoice(MENU_EXIT);
}

// Picks a game of the profile's group (no earlier than the first one)
static inline void SetGameIndex(SBProfile* a_profile, int a_game) {
    a_profile->m_gameIndex = g_minGameIndex > a_game ? g_minGameIndex : a_game;
}

// 0x8025F110
// Plays again, goes back to pick another game, or leaves
void SBTallyModule::DoMenuChoice(int a_choice) {
    switch (a_choice) {
    case MENU_PLAY_AGAIN: {
        LevelScreenBase* game = static_cast<LevelScreenBase*>(m_list);
        if (g_gameData->m_profileType == 2) {
            SetNextLevel(game->m_sceneIndex);
            SaveGame();
            SetState(STATE_LEAVE);
        } else {
            g_isGroupFinished = false;
            for (int i = 0; i < 4; i++) {
                ClearScores(g_gameData->GetProfile()->GetPlayer(i));
            }
            SetGameIndex(g_gameData->GetProfile(), 0);
            SetNextLevel(g_gameData->GetProfile()->GetGameSceneIndex(0));
            SaveGame();
            SetState(STATE_LEAVE);
        }
        break;
    }
    case MENU_CHOOSE_ANOTHER:
        for (int i = 0; i < 4; i++) {
            ClearScores(g_gameData->GetProfile()->GetPlayer(i));
        }
        g_gameData->GetProfile()->RemoveAllGroups();
        g_frontEndEntryPoint = LimitEntryPoint(1);
        SetNextLevel(0);
        SaveGame();
        SetState(STATE_LEAVE);
        break;
    case MENU_EXIT:
        if (g_gameData->m_profileType == 0) {
            g_frontEndEntryPoint = LimitEntryPoint(0);
        } else {
            g_frontEndEntryPoint = LimitEntryPoint(7);
        }
        SetNextLevel(0);
        SaveGame();
        SetState(STATE_LEAVE);
        break;
    }
}

// 0x8025F610
void SBTallyModule::ResetForGame() {
    m_timer = 0.0f;
    m_isSkipping = false;
    m_isCounted = false;
    if (m_widgets.m_goalBar != 0) {
        m_widgets.m_goalBar->SetVisible(false);
    }
    if (m_widgets.m_role != 0) {
        m_widgets.m_role->SetVisible(false);
    }
    if (m_widgets.m_rolePoints != 0) {
        m_widgets.m_rolePoints->SetVisible(false);
    }
    if (m_widgets.m_unlockMessage != 0 && m_unlockMessageKind >= 0) {
        m_widgets.m_unlockMessage->SetVisible(true);
        m_widgets.m_unlockMessage->SetFlash(0.5f);
        if (m_unlockMessageKind == 0) {
            m_widgets.m_unlockMessage->SetTextId("999-403");
        } else if (m_unlockMessageKind == 1) {
            m_widgets.m_unlockMessage->SetTextId("999-402");
        }
    }
    if (m_widgets.m_tieMessage != 0) {
        m_widgets.m_tieMessage->StopFlash(false);
    }
    for (int i = 0; i < ARRAY_SIZE(m_widgets.m_columns); i++) {
        const Vector2& full = m_widgets.m_columns[i].m_bars[0]->m_extents;
        m_widgets.m_columns[i].m_bars[0]->SetTexture("tx8_hud_tallystars");
        m_widgets.m_columns[i].m_bars[1]->SetVisible(false);
        m_widgets.m_columns[i].m_bars[2]->SetVisible(false);
        Vector2 size;
        size.x = full.x;
        size.y = 0.0f;
        m_widgets.m_columns[i].m_bars[0]->SetExtents(&size);
        m_widgets.m_columns[i].m_shownScore = 0.0f;
        m_widgets.m_columns[i].m_bars[0]->SetAlpha(0.0f, 0.0f);
        m_widgets.m_columns[i].m_score->SetText("0");
        m_widgets.m_columns[i].m_head->SetTextureUV(g_headUvs[1][0], g_headUvs[1][1],
                                                    g_headUvs[1][2], g_headUvs[1][3], 0.0f, 3);
        m_widgets.m_columns[i].m_head->StopWobble(0.0f);
        m_widgets.m_columns[i].m_isPlaceShown = false;
        m_widgets.m_columns[i].m_place = 1;
    }
    SetPlaces(true);
    m_widgets.m_title->SetTextId("999-400");
    GetHUD()->m_overlay->SetOverlayStyle(OT_CONTINUE);
}

// 0x8025F90C
void SBTallyModule::ResetForTotals() {
    m_timer = 0.0f;
    m_isSkipping = false;
    m_isCounted = false;
    if (m_widgets.m_unlockMessage != 0) {
        m_widgets.m_unlockMessage->StopFlash(false);
    }
    if (m_widgets.m_tieMessage != 0) {
        m_widgets.m_tieMessage->StopFlash(false);
    }
    for (int i = 0; i < ARRAY_SIZE(m_widgets.m_columns); i++) {
        Vector2 size = m_widgets.m_columns[i].m_bars[0]->m_extents;
        m_widgets.m_columns[i].m_bars[0]->SetTexture("tx8_hud_tally_game1");
        m_widgets.m_columns[i].m_bars[1]->SetVisible(true);
        m_widgets.m_columns[i].m_bars[2]->SetVisible(true);
        size.y = 0.0f;
        m_widgets.m_columns[i].m_bars[0]->SetExtents(&size);
        m_widgets.m_columns[i].m_bars[1]->SetExtents(&size);
        m_widgets.m_columns[i].m_bars[2]->SetExtents(&size);
        m_widgets.m_columns[i].m_shownScore = 0.0f;
        m_widgets.m_columns[i].m_bars[0]->SetAlpha(0.0f, 0.0f);
        m_widgets.m_columns[i].m_bars[1]->SetAlpha(0.0f, 0.0f);
        m_widgets.m_columns[i].m_bars[2]->SetAlpha(0.0f, 0.0f);
        m_widgets.m_columns[i].m_score->SetText("0");
        m_widgets.m_columns[i].m_head->SetTextureUV(g_headUvs[1][0], g_headUvs[1][1],
                                                    g_headUvs[1][2], g_headUvs[1][3], 0.0f, 3);
        m_widgets.m_columns[i].m_head->StopWobble(0.0f);
        m_widgets.m_columns[i].m_isPlaceShown = false;
        m_widgets.m_columns[i].m_place = 1;
    }
    SetPlaces(false);
    if (g_gameData->m_profileType == 0) {
        if (m_widgets.m_goalBar != 0) {
            m_widgets.m_goalBar->SetVisible(true);
        }
        if (m_widgets.m_role != 0) {
            m_widgets.m_role->SetVisible(true);
            m_widgets.m_role->SetFlash(0.25f);
        }
        if (m_widgets.m_rolePoints != 0) {
            m_widgets.m_rolePoints->SetVisible(true);
            m_widgets.m_rolePoints->SetFlash(0.25f);
        }
        m_widgets.m_title->SetTextId("999-401");
    } else {
        m_widgets.m_title->SetTextId("999-404");
    }
    m_step = 0;
    GetHUD()->m_overlay->SetOverlayStyle(OT_BACK_CONTINUE);
}

// 0x8025FC20
void SBTallyModule::ResetForWinner() {
    m_timer = 0.0f;
    m_isSkipping = false;
    m_isCounted = false;
    if (m_widgets.m_unlockMessage != 0) {
        m_widgets.m_unlockMessage->StopFlash(false);
    }
    if (m_widgets.m_tieMessage != 0) {
        m_widgets.m_tieMessage->StopFlash(false);
    }
    for (int i = 0; i < ARRAY_SIZE(m_widgets.m_columns); i++) {
        m_widgets.m_columns[i].m_bars[0]->SetVisible(false);
        m_widgets.m_columns[i].m_bars[1]->SetVisible(false);
        m_widgets.m_columns[i].m_bars[2]->SetVisible(false);
        m_widgets.m_columns[i].m_score->SetVisible(false);
        m_widgets.m_columns[i].m_head->SetVisible(false);
        m_widgets.m_columns[i].m_name->SetVisible(false);
    }
    m_widgets.m_title->SetVisible(false);
    GetHUD()->m_overlay->SetOverlayStyle(OT_CONTINUE);
}

// 0x8025FD64
bool SBTallyModule::Stop() {
    if (m_countSound != 0) {
        StopCountSound(false, false);
    }
    if (m_widgets.m_confetti != 0) {
        Destroy(m_widgets.m_confetti);
        m_widgets.m_confetti = 0;
    }
    g_menuNav.m_isCameraBlendIgnored = false;
    return true;
}

// 0x8025FDD0
void SBTallyModule::Show() {
    DisplayLayout* shown = m_hud->m_activeLayout;
    if (shown != 0) {
        m_widgets.m_previousLayoutName = shown->m_name;
    } else {
        m_widgets.m_previousLayoutName = "";
    }
    if (m_widgets.m_layout != 0) {
        m_hud->SetActiveLayout(m_widgets.m_layout->m_name);
    }
    ResetForGame();
    g_menuNav.m_isCameraBlendIgnored = true;
}

// 0x8025FE68
void SBTallyModule::Hide() {
    g_menuNav.m_isCameraBlendIgnored = false;
    if (m_widgets.m_previousLayoutName.Length() == 0) {
        if (m_widgets.m_layout != 0) {
            m_widgets.m_layout->SetFade(0.0f, 0.25f);
        }
    } else {
        m_hud->SetActiveLayout(m_widgets.m_previousLayoutName);
    }
    GetHUD()->m_overlay->SetOverlayStyle(OT_NONE);
}

// 0x8025FEEC
void SBTallyModule::SetUnlockMessage(int a_kind) {
    if (a_kind != 0 && a_kind != 1) {
        return;
    }
    m_unlockMessageKind = a_kind;
}

// 0x8025FF04
void SBTallyModule::SetPlaces(bool a_thisGame) {
    Array<int> players;
    Array<int> scores;
    for (int i = 0; i < 4; i++) {
        int score = 0;
        PlayerRecord* player = g_gameData->GetProfile()->GetPlayer(i);
        if (player != 0) {
            if (a_thisGame) {
                score = (int)player->m_lastScore;
            } else {
                float first, second, third;
                score = (int)GetScores(player, &first, &second, &third);
            }
        }
        if (i == 0) {
            scores.Add(score);
            players.Add(i);
        } else {
            bool inserted = false;
            for (int j = 0; j < i; j++) {
                if (score > scores[j]) {
                    scores.Insert(j, score);
                    players.Insert(j, i);
                    inserted = true;
                    break;
                }
            }
            if (!inserted) {
                scores.Add(score);
                players.Add(i);
            }
        }
    }
    int medal = 0;
    for (int i = 0; i < 4; i++) {
        m_widgets.m_columns[players[i]].m_place = medal;
        if (i < ARRAY_SIZE(m_widgets.m_columns) - 1) {
            if (scores[i] > scores[i + 1]) {
                medal++;
            }
        } else if (medal != 0) {
            m_widgets.m_columns[players[i]].m_place = 3;
            for (int j = i - 1; scores[j] == scores[i]; j--) {
                m_widgets.m_columns[players[j]].m_place = 3;
            }
        }
    }
    players.Clear();
    scores.Clear();
}

// 0x80260378
void SBTallyModule::StartCountSound() {
    if (m_countSound == 0) {
        SBLevel* level = static_cast<SBLevel*>(g_world);
        if (level != 0) {
            level->StopSound(0.0f);
            m_countSound = level->PlaySound(0.0f, "tally_roll", false, false);
            unk180 = -1;
        }
    }
}

// 0x802603F8
void SBTallyModule::StopCountSound(bool a_sting, bool a_isFinal) {
    if (m_countSound != 0) {
        if (g_world != 0) {
            static_cast<SBLevel*>(g_world)->StopSound(0.0f);
        }
        m_countSound = 0;
        unk180 = -1;
    }
    if (a_sting) {
        SBLevel* level = static_cast<SBLevel*>(g_world);
        if (level != 0) {
            if (a_isFinal) {
                if (m_isTied) {
                    level->PlaySound(0.0f, "tally_tie", false, false);
                } else {
                    level->PlaySound(0.0f, "tally_sting2", false, false);
                }
            } else {
                level->PlaySound(0.0f, "tally_sting1", false, false);
            }
        }
    }
}

// 0x802604EC
void SBTallyModule::PlayWinnerLine() {
    if (m_playsWinnerLine) {
        SoundManager* sounds = g_world->m_sounds;
        if (sounds != 0) {
            StringArray names;
            for (int i = 13; i < 16; i++) {
                String name;
                name.Format("VO_%s_Gen_0%d", m_winner.CStr(), i);
                names.Add(name);
            }
            GameObjectHandle nowhere;
            sounds->PlayVO(names, 1, 2.0f, &nowhere);
        }
    }
}

// The group's game at the index (NULL if there's none)
static inline SBGameGroupGame* GetGroupGame(const SBGameGroup* a_group, unsigned int a_index) {
    return a_index < a_group->m_gameCount ? a_group->m_games.m_data[a_index] : 0;
}

// 0x8026061C
void SBTallyModule::DecideNext() {
    const SBGameData* profiles = g_gameData;
    int mode = profiles->m_profileType;
    if (mode == 0) {
        if (!m_isTieBreakOver) {
            if (g_gameData->m_profiles[mode].IsLastGameOfGroup() || g_gameData->m_isTripletComplete) {
                m_isGroupOver = true;
                g_gameData->m_isTripletComplete = true;
                String name;
                if (g_gameData->GetGroupWinner(&name)) {
                    SBProfile* profile = g_gameData->GetProfile();
                    if (profile->m_groupIndex < profile->m_groupCount - 1) {
                        SBGameGroup* group = profile->GetGroupAt(profile->m_groupIndex + 1);
                        if (group != 0) {
                            int count = group->m_gameCount;
                            for (int i = 0; i < count; i++) {
                                SBGameGroupGame* game =
                                    GetGroupGame(group, i);
                                if (game != 0) {
                                    g_gameData->m_unlocks.UnlockGame(GetMiniGameIndex(game->m_id));
                                }
                            }
                        }
                    }
                    if (g_gameData->GetProfile()->GetTieBreakerGame() == -1) {
                        g_gameData->m_isTripletComplete = false;
                        SBLevel* level = static_cast<SBLevel*>(g_world);
                        if (level != 0) {
                            level->SetPickedRoleCharacter(name.CStr());
                            level->SetCharacterInRole("talentscout", "winner", name.CStr());
                            AwardHermitRole();
                        }
                    }
                }
            } else {
                m_nextScreen = g_gameData->GetProfile()->PushGameIndex();
            }
        } else {
            g_gameData->m_isTripletComplete = false;
            AwardHermitRole();
        }
    } else if (mode == 1 && (!m_isTieBreakOver || (m_isTieBreakOver && m_isAudition))) {
        if (g_gameData->GetProfile()->IsLastGameOfGroup()) {
            m_isGroupOver = true;
            g_isGroupFinished = true;
        } else {
            m_nextScreen = g_gameData->GetProfile()->PushGameIndex();
        }
    }
    SaveGame();
}

// 0x802608C0
bool SBTallyModule::IsAudition() {
    bool found = false;
    if (m_list != 0) {
        MiniGameInfo* game = GetMiniGame(static_cast<LevelScreenBase*>(m_list)->m_sceneIndex);
        if (game != 0) {
            found = g_gameData->IsTieBreakerPlayedAsAudition(game->m_id);
        }
    }
    return found;
}

TallyHead g_tallyHeads[6] = {
    TallyHead("Krabs", "tx8_fe_tallykrabs"),
    TallyHead("Patrick", "tx8_fe_tallypatrick"),
    TallyHead("Plankton", "tx8_fe_tallyplankton"),
    TallyHead("Sandy", "tx8_fe_tallysandy"),
    TallyHead("SpongeBob", "tx8_fe_tallyspongebob"),
    TallyHead("Squidward", "tx8_fe_tallysquidward"),
};
