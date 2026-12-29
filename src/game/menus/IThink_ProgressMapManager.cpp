// The file name is made up (the original's isn't known).
// The progress map: flies the camera over the locations to the player's progress, puts a clapperboard
// and icons on their screens and then shows the leaders' scores. The names are made up, but for the
// script part of gmfPMM_Start.

#include "game/menus/IThink_ProgressMapManager.h"
#include "game/system/SBGame.h"
#include "game/system/SBLevel.h"
#include "game/system/SBGameGroup.h"
#include "game/ui/IThinkMiniMap.h"
#include "game/ui/SBDisplayModule.h"
#include "game/ui/DisplayLayout.h"
#include "game/ui/widgets/TextWidget.h"
#include "game/ui/widgets/TextureWidget.h"
#include "game/UnlockIds.h"
#include "engine/camera/Camera.h"
#include "engine/objects/ScriptedObject.h"
#include "game/system/GameObjectType.h"
#include "gmThread.h"
#include "gmMachine.h"

extern "C" {
RwFrame* RwFrameTransform(RwFrame* a_frame, const RwMatrixTag* a_matrix, int a_combine);
}

// Stands in for WorldDisplay (object type 0x51), only the parts used
class ProgressMapDisplay : public ScriptedObject {
public:
    /* 0x70 */ float m_dt;
    /* 0x74 */ const char* m_fontFile;
    /* 0x78 */ bool m_isEnabled;
    /* 0x7C */ SBDisplayModule* m_displayModule;

    DisplayLayout* GetActiveLayout() const { return m_displayModule->m_activeLayout; }
};

static int gmfPMM_Start(gmThread* a_thread);

static IThink_ProgressMapManager* GetThisProgressMap(gmThread* a_thread);

static const char* s_arrivalSounds[8] = {  // one per location
    "progmap_krusty", "progmap_goo",   "progmap_boat",   "progmap_bowl",
    "progmap_chum",   "progmap_jelly", "progmap_prison", "progmap_town",
};

static const char* s_roles[9] = {  // one per location
    "waiter", "lookout", "police", "maestro", "captive", "hunter", "prison", "stunt", "hermit",
};

// The leaders' heights on screen and sizes
static float s_leaderHeights[4] = {0.75f, 0.6f, 0.37f, 0.12f};
static float s_leaderSizes[4] = {0.15f, 0.18f, 0.22f, 0.3f};

// 0x802B0BE8
IThink_ProgressMapManagerLocation::IThink_ProgressMapManagerLocation()
{
}

// 0x802B0BF4
IThink_ProgressMapManager::~IThink_ProgressMapManager()
{
}

// 0x802B0C74
IThink_ProgressMapManager* CreateIThink_ProgressMapManager(GameObject* a_object, IThink_ProgressMapManagerData* a_data)
{
    IThink_ProgressMapManager* progressMap =
        static_cast<IThink_ProgressMapManager*>(MemAlloc(sizeof(IThink_ProgressMapManager), 0));
    new (progressMap) IThink_ProgressMapManager;
    progressMap->SetOwner(a_object);
    progressMap->m_cameraName = a_data->m_cameraName;
    progressMap->m_times = a_data->m_times;
    for (int i = 0; i < ARRAY_SIZE(progressMap->m_locations); i++) {
        progressMap->m_locations[i].m_objectName = a_data->m_locations[i].m_objectName;
        progressMap->m_locations[i].m_object = GameObjectHandle();
        progressMap->m_locations[i].m_iconTexture = a_data->m_locations[i].m_iconTexture;
        progressMap->m_locations[i].m_icon = 0;
        progressMap->m_locations[i].m_roleBackground = 0;
        progressMap->m_locations[i].m_winner = 0;
    }
    progressMap->m_backgroundTexture = a_data->m_backgroundTexture;
    for (int i = 0; i < ARRAY_SIZE(progressMap->m_winnerTextures); i++) {
        progressMap->m_winnerTextures[i] = a_data->m_winnerTextures[i];
    }
    progressMap->m_clapperTexture = a_data->m_clapperTexture;
    progressMap->m_clapperUpperTexture = a_data->m_clapperUpperTexture;
    progressMap->m_previewProgress = a_data->m_previewProgress;
    progressMap->m_previewWinner = a_data->m_previewWinner;
    BindPMMLib(g_scriptMachine);
    return progressMap;
}

// 0x802B0EE0
void IThink_ProgressMapManager::Release()
{
    this->~IThink_ProgressMapManager();
    MemFree(this);
}

// The preview's location if in range, else the save's progress (the hermit's once every game's been
// played and the role is awarded)
static inline void FindTarget(int a_preview, int& a_target)
{
    if (a_preview >= 0 && a_preview < 9) {
        a_target = a_preview;
        return;
    }
    int hermit = -1;
    if (g_world != 0) {
        hermit = static_cast<SBLevel*>(g_world)->FindRoleCharacter("hermit");
    }
    if (g_gameData->GetProfile()->IsLastGame() && hermit != -1) {
        a_target = IThink_ProgressMapManager::HERMIT_LOCATION;
    } else {
        int place = g_gameData->GetProfile()->m_groupIndex;
        a_target = place;
        if (a_target == -1) {
            a_target = 0;
        }
    }
}

// 0x802B0F24
bool IThink_ProgressMapManager::Activate()
{
    GameObject* owner = GetMapObject();
    GameObject* camera = owner->m_world->FindObject(m_cameraName);
    if (camera != 0 && (camera->m_typeFlags & TYPE_FLAG_CAMERA)) {
        m_camera = camera->m_handle;
        static_cast<Camera*>(camera)->TrackOnly(owner, 1.0f);
    }
    m_location = 0;
    FindTarget(m_previewProgress, m_target);
    for (int i = 0; i < ARRAY_SIZE(m_locations); i++) {
        GameObject* object = owner->m_world->FindObject(m_locations[i].m_objectName);
        if (object != 0 && object->GetType() == GOT_WORLD_DISPLAY) {
            ProgressMapDisplay* display = static_cast<ProgressMapDisplay*>(object);
            m_locations[i].m_object = object->m_handle;
            if (i == 0) {
                RwMatrixTag* matrix = RwFrameGetLTM(object->m_frame);
                matrix->flags &= ~MATRIX_IDENTITY;
                RwFrameTransform(owner->m_frame, matrix, 0);
            }
            m_locations[i].m_position = RwFrameGetLTM(object->m_frame)->pos;
            String name;
            name.Format("Location%d", i);
            Vector2 size;
            size.x = 320.0f;
            size.y = 240.0f;
            display->m_displayModule->SetResolution(&size);
            DisplayLayout* screen = display->m_displayModule->AddLayout(name, String::EmptyString());
            if (screen != 0) {
                CreateLocationWidgets(i, screen);
                screen->Init();
                screen->m_justify = JT_MIDDLE_CENTER;
                display->m_displayModule->SetActiveLayout(name);
            }
            display->m_isEnabled = false;
        }
    }
    SetState(STATE_IDLE);
    return true;
}

// 0x802B11AC
void IThink_ProgressMapManager::CreateLocationWidgets(int a_location, DisplayLayout* a_screen)
{
    String screenName = a_screen->m_name;
    if (a_location == m_target && a_location != HERMIT_LOCATION) {
        TextureWidget* base =
            static_cast<TextureWidget*>(a_screen->AddWidget("ClapperBoardBase", WT_TEXTURE, -1));
        if (base != 0) {
            base->SetTexture(m_clapperTexture);
            base->SetTextureUV(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3);
            base->m_justify = JT_TOP_LEFT;
            if (a_location % 2 == 1) {
                base->SetPosition(0.25f, 0.5f, 0.0f, 3);
            } else {
                base->SetPosition(0.25f, 0.7f, 0.0f, 3);
            }
            Vector2 upperSize;
            Vector2 size;
            size.x = 0.4f;
            size.y = 0.4f;
            base->SetExtents(&size);
            base->m_useLayout = false;
            base->Update(0.0f);
            m_clapper = base;

            TextureWidget* upper =
                static_cast<TextureWidget*>(a_screen->AddWidget("ClapperBoardUpper", WT_TEXTURE, -1));
            if (upper != 0) {
                base->AttachChild(upper);
                upper->SetTexture(m_clapperUpperTexture);
                upper->SetTextureUV(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3);
                upper->m_justify = JT_BOTTOM_LEFT;
                upper->SetPosRelativeToParent(true, false);
                upper->SetPosition(0.0f, 0.0f, 0.0f, 3);
                upperSize.x = 0.4f;
                upperSize.y = 0.4f;
                upperSize.y *= 0.25f;
                upper->SetExtents(&upperSize);
                upper->m_useLayout = false;
                upper->SetRotation(-0.7853982f, 0.0f, 3);
                upper->Update(0.0f);
                m_clapperUpper = upper;
            }
            m_clapper->SetVisible(false);
            m_clapper->SetScale(0.01f, 0.01f, 0.0f, 3);
            m_clapperUpper->SetVisible(false);
            m_clapperUpper->SetScale(0.01f, 0.01f, 0.0f, 3);

            TextWidget* roleText =
                static_cast<TextWidget*>(a_screen->AddWidget("RoleText", WT_TEXT, -1));
            if (roleText != 0) {
                base->AttachChild(roleText);
                roleText->SetTextId("999-819");
                roleText->m_justify = JT_BOTTOM_CENTER;
                roleText->SetPosRelativeToParent(true, true);
                roleText->SetPosition(0.0f, 0.0f, 0.0f, 3);
                roleText->m_parentAnchorX = 0.3f;
                roleText->m_parentAnchorY = 0.665f;
                roleText->SetScale(0.7f, 0.7f, 0.0f, 3);
                roleText->SetFont("sbprogressmap.fon");
                roleText->m_style = 4;
                roleText->m_useLayout = false;
                roleText->Update(0.0f);
                m_roleText = roleText;
                m_roleText->SetVisible(false);
            }
            TextWidget* hostText =
                static_cast<TextWidget*>(a_screen->AddWidget("HostText", WT_TEXT, -1));
            if (hostText != 0) {
                base->AttachChild(hostText);
                hostText->SetTextId("999-839");
                hostText->m_justify = JT_BOTTOM_CENTER;
                hostText->SetPosRelativeToParent(true, true);
                hostText->SetPosition(0.0f, 0.0f, 0.0f, 3);
                hostText->m_parentAnchorX = 0.3f;
                hostText->m_parentAnchorY = 0.35f;
                hostText->SetScale(0.7f, 0.7f, 0.0f, 3);
                hostText->SetFont("sbprogressmap.fon");
                hostText->m_style = 4;
                hostText->m_useLayout = false;
                hostText->Update(0.0f);
                m_hostText = hostText;
                m_hostText->SetVisible(false);
            }
            TextWidget* roleName =
                static_cast<TextWidget*>(a_screen->AddWidget("RoleName", WT_TEXT, -1));
            if (roleName != 0) {
                base->AttachChild(roleName);
                roleName->SetTextId(GetCutSceneCharacter(a_location)->m_roleNameTextId);
                roleName->m_justify = JT_BOTTOM_CENTER;
                roleName->SetPosRelativeToParent(true, true);
                roleName->SetPosition(0.0f, 0.0f, 0.0f, 3);
                roleName->m_parentAnchorX = 0.5f;
                roleName->m_parentAnchorY = 0.832f;
                roleName->SetScale(0.7f, 0.7f, 0.0f, 3);
                roleName->SetFont("sbprogressmap.fon");
                roleName->m_style = 4;
                roleName->m_useLayout = false;
                roleName->Update(0.0f);
                m_roleName = roleName;
                m_roleName->SetVisible(false);
            }
            TextWidget* hostName =
                static_cast<TextWidget*>(a_screen->AddWidget("HostName", WT_TEXT, -1));
            if (hostName != 0) {
                base->AttachChild(hostName);
                hostName->SetTextId(GetCutSceneCharacter(a_location)->m_hostNameTextId);
                hostName->m_justify = JT_BOTTOM_CENTER;
                hostName->SetPosRelativeToParent(true, true);
                hostName->SetPosition(0.0f, 0.0f, 0.0f, 3);
                hostName->m_parentAnchorX = 0.5f;
                hostName->m_parentAnchorY = 0.515f;
                hostName->SetScale(0.7f, 0.7f, 0.0f, 3);
                hostName->SetFont("sbprogressmap.fon");
                hostName->m_style = 4;
                hostName->m_useLayout = false;
                hostName->Update(0.0f);
                m_hostName = hostName;
                m_hostName->SetVisible(false);
            }
        }
    }

    String name;
    name.Format("%s_icon", screenName.m_chars);
    TextureWidget* icon =
        static_cast<TextureWidget*>(a_screen->AddWidget(name.m_chars, WT_TEXTURE, -1));
    if (icon != 0) {
        icon->SetTexture(m_locations[a_location].m_iconTexture);
        icon->SetTextureUV(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3);
        icon->m_justify = JT_MIDDLE_CENTER;
        if (a_location % 2 == 1 || a_location == HERMIT_LOCATION) {
            icon->SetPosition(0.25f, 0.5f, 0.0f, 3);
        } else {
            icon->SetPosition(0.25f, 0.7f, 0.0f, 3);
        }
        Vector2 size;
        size.x = 0.6f;
        size.y = 0.6f;
        icon->SetExtents(&size);
        icon->m_useLayout = false;
        icon->Update(0.0f);
        m_locations[a_location].m_icon = icon;
    }

    if (a_location < m_target || a_location == HERMIT_LOCATION) {
        String backgroundName;
        backgroundName.Format("%s_rolebackground", screenName.m_chars);
        TextureWidget* background =
            static_cast<TextureWidget*>(a_screen->AddWidget(backgroundName.m_chars, WT_TEXTURE, -1));
        if (background != 0) {
            background->SetTexture(m_backgroundTexture);
            background->SetTextureUV(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3);
            background->m_justify = JT_MIDDLE_CENTER;
            background->SetPosition(0.45f, 0.25f, 0.0f, 3);
            Vector2 size;
            size.x = 0.3f;
            size.y = 0.3f;
            background->SetExtents(&size);
            background->m_useLayout = false;
            background->Update(0.0f);
            background->SetThrob(0.9f, 1.1f, 0.5f, 0.0f);
            m_locations[a_location].m_roleBackground = background;
            if (a_location == HERMIT_LOCATION) {
                background->SetVisible(false);
            }
        }
        String winnerName;
        winnerName.Format("%s_roleWinner", screenName.m_chars);
        TextureWidget* winnerIcon =
            static_cast<TextureWidget*>(a_screen->AddWidget(winnerName.m_chars, WT_TEXTURE, -1));
        if (winnerIcon != 0) {
            int winner;
            if (m_previewWinner >= 0 && m_previewWinner < 6) {
                winner = m_previewWinner;
            } else if (g_world != 0) {
                winner = static_cast<SBLevel*>(g_world)->FindRoleCharacter(s_roles[a_location]);
            } else {
                winner = 0;
            }
            //! @bug: winner is -1 until the role is awarded (always so at the hermit's location), so this
            //! reads m_backgroundTexture (the widget is hidden there)
#if AVOID_UB || FIX_BUGS
            winnerIcon->SetTexture(winner >= 0 ? m_winnerTextures[winner] : m_backgroundTexture);
#else
            winnerIcon->SetTexture(m_winnerTextures[winner]);
#endif
            winnerIcon->SetTextureUV(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3);
            winnerIcon->m_justify = JT_MIDDLE_CENTER;
            winnerIcon->SetPosition(0.45f, 0.25f, 0.0f, 3);
            Vector2 size;
            size.x = 0.3f;
            size.y = 0.3f;
            winnerIcon->SetExtents(&size);
            winnerIcon->m_useLayout = false;
            winnerIcon->Update(0.0f);
            winnerIcon->SetThrob(1.1f, 0.9f, 0.5f, 0.0f);
            if (a_location == HERMIT_LOCATION) {
                winnerIcon->SetVisible(false);
            }
            m_locations[a_location].m_winner = winnerIcon;
        }
    }
    if (a_location == HERMIT_LOCATION && m_target != 0) {
        CreateScoreboard(a_screen);
    }
}

// 0x802B1EF0
void IThink_ProgressMapManager::CreateScoreboard(DisplayLayout* a_screen)
{
    if (a_screen == 0) {
        return;
    }
    TextWidget* title =
        static_cast<TextWidget*>(a_screen->AddWidget("LeaderTitle", WT_TEXT, -1));
    if (title != 0) {
        if (m_target == HERMIT_LOCATION) {
            title->SetTextId("1000-105");
        } else {
            title->SetTextId("1000-104");
        }
        title->m_justify = JT_BOTTOM_CENTER;
        title->SetPosition(0.5f, 0.95f, 0.0f, 3);
        title->SetScale(0.7f, 0.7f, 0.0f, 3);
        title->SetFont("sbspongeboy.fon");
        SetWidgetColor(title, 0xFF, 0xFF, 0, 0);
        title->m_useLayout = false;
        title->Update(0.0f);
        title->SetVisible(true);
    }

    // The players, from the lowest score to the highest
    Array<int> icons;
    Array<int> scores;
    for (int i = 0; i < 4; i++) {
        int score = 0;
        PlayerRecord* player = g_gameData->GetProfile()->GetPlayer(i);
        if (player != 0) {
            score = (int)player->GetTotalScore();
        }
        if (i == 0) {
            scores.Add(score);
            icons.Add(GetCharacterIndex(player->m_name));
        } else {
            bool placed = false;
            for (int j = 0; j < i; j++) {
                if (score < ElementAt(scores, j)) {
                    scores.Insert(j, score);
                    icons.Insert(j, GetCharacterIndex(player->m_name));
                    placed = true;
                    break;
                }
            }
            if (!placed) {
                scores.Add(score);
                icons.Add(GetCharacterIndex(player->m_name));
            }
        }
    }

    for (int i = 0; i < ARRAY_SIZE(m_leaders); i++) {
        String name;
        name.Format("score_%d", i);
        TextureWidget* background =
            static_cast<TextureWidget*>(a_screen->AddWidget(name.m_chars, WT_TEXTURE, -1));
        if (background != 0) {
            background->SetTexture(m_backgroundTexture);
            background->SetTextureUV(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3);
            background->m_justify = JT_MIDDLE_CENTER;
            background->SetPosition(0.8f, s_leaderHeights[i], 0.0f, 3);
            Vector2 size;
            size.x = s_leaderSizes[i];
            size.y = s_leaderSizes[i];
            background->SetExtents(&size);
            background->m_useLayout = false;
            background->Update(0.0f);
            m_leaders[i][0] = background;
        }

        String iconName;
        iconName.Format("scoreIcon_%d", i);
        TextureWidget* icon =
            static_cast<TextureWidget*>(a_screen->AddWidget(iconName.m_chars, WT_TEXTURE, -1));
        if (icon != 0) {
            icon->SetTexture(m_winnerTextures[icons[i]]);
            icon->SetTextureUV(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3);
            icon->m_justify = JT_MIDDLE_CENTER;
            icon->SetPosition(0.8f, s_leaderHeights[i], 0.0f, 3);
            Vector2 size;
            size.x = s_leaderSizes[i];
            size.y = s_leaderSizes[i];
            icon->SetExtents(&size);
            icon->m_useLayout = false;
            icon->Update(0.0f);
            m_leaders[i][1] = icon;
        }

        String textName;
        textName.Format("scoretext_%d", i);
        TextWidget* text =
            static_cast<TextWidget*>(a_screen->AddWidget(textName.m_chars, WT_TEXT, -1));
        if (text != 0) {
            text->SetTextId("1000-0");
            String value;
            value.Format("%d", scores[i]);
            text->SetText(value);
            text->m_justify = JT_MIDDLE_RIGHT;
            text->SetPosition(0.68f, s_leaderHeights[i], 0.0f, 3);
            text->SetScale(0.6f, 0.6f, 0.0f, 3);
            text->SetFont("sbspongeboy.fon");
            SetWidgetColor(text, 0xFF, 0xFF, 0, 0);
            text->m_useLayout = false;
            text->Update(0.0f);
            m_leaders[i][2] = text;
        }
        ShowLeader(i, false);
    }
}

// 0x802B2830
void IThink_ProgressMapManager::SetState(int a_state)
{
    if (a_state == STATE_FLY) {
        for (int i = 0; i < ARRAY_SIZE(m_locations); i++) {
            GameObject* object = GetObject(m_locations[i].m_object);
            if (object != 0) {
                static_cast<ProgressMapDisplay*>(object)->m_isEnabled = true;
            }
        }
        if (m_target != 0) {
            PlaySound("progmap_star");
        }
    }
    m_stateTime = 0.0f;
    m_state = a_state;
    m_step = 0;
}

// 0x802B2970
void IThink_ProgressMapManager::Update(float a_dt)
{
    switch (m_state) {
    case STATE_FLY:
        UpdateFlight(a_dt);
        break;
    case STATE_CLAPPER_APPEAR:
        UpdateClapperAppear(a_dt);
        break;
    case STATE_CLAPPER_CLOSE:
        UpdateClapperClose(a_dt);
        break;
    case STATE_FLY_TO_END:
        UpdateFlyToEnd(a_dt);
        break;
    case STATE_SCORES:
        UpdateScores(a_dt);
        break;
    case STATE_WINNER:
        UpdateWinner(a_dt);
        break;
    case STATE_END:
        UpdateEnd(a_dt);
        break;
    }
}

// A cosine ease of a fraction, clamped
static inline float EaseInOut(float a_fraction, const float& a_min, const float& a_max)
{
    return -0.5f * cosf(3.1415927f * Clamp(a_fraction, a_min, a_max)) + 0.5f;
}

// 0x802B29E4
void IThink_ProgressMapManager::UpdateFlight(float a_dt)
{
    if (m_location == m_target) {
        if (m_target == HERMIT_LOCATION) {
            SetState(STATE_SCORES);
        } else {
            PlaySound("progmap_clapper_appear");
            SetState(STATE_CLAPPER_APPEAR);
        }
        return;
    }
    m_stateTime += a_dt;
    if (m_step == 0) {
        PlaySound("progmap_camera");
        m_step++;
    }
    if (m_stateTime >= m_times.m_moveTime) {
        m_location++;
        m_stateTime = 0.0f;
        m_step = 0;
        GameObject* object = IComponent::m_owner;
        Matrix matrix = object->GetMatrix();
        matrix.pos = m_locations[m_location].m_position;
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(object->m_frame, &matrix, 0);
    } else {
        if (m_step == 1 && m_location + 1 < m_target && m_stateTime >= 0.95 * m_times.m_moveTime) {
            PlaySound("progmap_star");
            m_step++;
        }
        GameObject* object = IComponent::m_owner;
        Matrix matrix = object->GetMatrix();
        float fraction = m_stateTime / m_times.m_moveTime;
        Vector3 from = m_locations[m_location].m_position;
        Vector3 to = m_locations[m_location + 1].m_position;
        float eased = -0.5f * cosf(3.1415927f * Clamp(fraction, 0.0f, 1.0f)) + 0.5f;
        float halfDrop = (from.y - to.y) / 2.0f;
        float cosine = (float)cos(3.1415927f * eased);
        matrix.pos.x = eased * (to.x - from.x) + from.x;
        matrix.pos.y = (halfDrop * cosine + from.y) - halfDrop;
        matrix.pos.z = eased * (to.z - from.z) + from.z;
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(object->m_frame, &matrix, 0);
    }
}

// 0x802B2DDC
void IThink_ProgressMapManager::UpdateClapperAppear(float a_dt)
{
    m_stateTime += a_dt;
    if (m_stateTime >= m_times.m_appearTime) {
        if (m_roleName != 0) {
            m_roleName->SetVisible(true);
        }
        if (m_hostName != 0) {
            m_hostName->SetVisible(true);
        }
        if (m_roleText != 0) {
            m_roleText->SetVisible(true);
        }
        if (m_hostText != 0) {
            m_hostText->SetVisible(true);
        }
        SetState(STATE_CLAPPER_CLOSE);
    } else {
        if (m_step == 0) {
            m_step++;
            if (m_locations[m_target].m_icon != 0) {
                m_locations[m_target].m_icon->SetThrob(1.0f, 1.6f, 0.25f, 0.0f);
                m_locations[m_target].m_icon->StopThrob(m_times.m_appearTime);
                PlaySound(s_arrivalSounds[m_target]);
            }
            if (m_clapper != 0) {
                m_clapper->SetVisible(true);
                m_clapper->SetScale(1.0f, 1.0f, m_times.m_appearTime, 3);
                m_clapperUpper->SetVisible(true);
                m_clapperUpper->SetScale(1.0f, 1.0f, m_times.m_appearTime, 3);
                m_clapper->SetPosition(0.55f, 0.5f, m_times.m_appearTime, 1);
            }
        }
    }
}

// 0x802B2FB4
void IThink_ProgressMapManager::UpdateClapperClose(float a_dt)
{
    m_stateTime += a_dt;
    if (m_step == 0) {
        if (m_stateTime >= m_times.m_closeDelay) {
            m_step++;
            m_clapperUpper->SetRotation(0.0f, 0.25f, 1);
        }
    } else if (m_stateTime >= 0.25f + m_times.m_closeDelay) {
        PlaySound("progmap_clapper");
        if (m_target != 0) {
            PlaySound("progmap_camera");
            SetState(STATE_FLY_TO_END);
        } else {
            SetState(STATE_END);
        }
    }
}

// 0x802B30A8
void IThink_ProgressMapManager::UpdateFlyToEnd(float a_dt)
{
    m_stateTime += a_dt;
    if (m_stateTime >= m_times.m_moveTime) {
        GameObject* object = IComponent::m_owner;
        Matrix matrix = object->GetMatrix();
        matrix.pos = m_locations[HERMIT_LOCATION].m_position;
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(object->m_frame, &matrix, 0);
        if (m_clapper != 0) {
            m_clapper->SetVisible(false);
        }
        if (m_clapperUpper != 0) {
            m_clapperUpper->SetVisible(false);
        }
        if (m_roleName != 0) {
            m_roleName->SetVisible(false);
        }
        if (m_hostName != 0) {
            m_hostName->SetVisible(false);
        }
        if (m_roleText != 0) {
            m_roleText->SetVisible(false);
        }
        if (m_hostText != 0) {
            m_hostText->SetVisible(false);
        }
        SetState(STATE_SCORES);
    } else {
        GameObject* object = IComponent::m_owner;
        Matrix matrix = object->GetMatrix();
        float fraction = m_stateTime / m_times.m_moveTime;
        Vector3 from = m_locations[m_location].m_position;
        Vector3 to = m_locations[HERMIT_LOCATION].m_position;
        float eased = EaseInOut(fraction, 0.0f, 1.0f);
        matrix.pos.x = eased * (to.x - from.x) + from.x;
        matrix.pos.y = eased * (to.y - from.y) + from.y;
        matrix.pos.z = eased * (to.z - from.z) + from.z;
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(object->m_frame, &matrix, 0);
    }
}

// 0x802B3430
void IThink_ProgressMapManager::UpdateScores(float a_dt)
{
    m_stateTime += a_dt;
    if (m_step < ARRAY_SIZE(m_leaders)) {
        if (m_stateTime >= m_times.m_scoreDelay) {
            PlaySound("progmap_player_stamp");
            ShowLeader(m_step, true);
            m_step++;
            m_stateTime = 0.0f;
        }
    } else if (m_stateTime >= m_times.m_scoreDelay) {
        if (m_target == HERMIT_LOCATION) {
            SetState(STATE_WINNER);
        } else {
            SetState(STATE_END);
        }
    }
}

// 0x802B3510
void IThink_ProgressMapManager::UpdateWinner(float a_dt)
{
    m_stateTime += a_dt;
    if (m_step == 0) {
        PlaySound("progmap_winner_stap");
        if (m_locations[m_target].m_roleBackground != 0) {
            m_locations[m_target].m_roleBackground->SetPosition(0.35f, 0.7f, 0.0f, 3);
            m_locations[m_target].m_roleBackground->SetVisible(true);
            m_locations[m_target].m_roleBackground->SetThrob(1.0f, 1.5f, m_times.m_scoreDelay / 4.0f, 0.0f);
            m_locations[m_target].m_roleBackground->StopThrob(m_times.m_scoreDelay);
        }
        if (m_locations[m_target].m_winner != 0) {
            m_locations[m_target].m_winner->SetPosition(0.35f, 0.7f, 0.0f, 3);
            m_locations[m_target].m_winner->SetVisible(true);
            m_locations[m_target].m_winner->SetThrob(1.0f, 1.5f, m_times.m_scoreDelay / 4.0f, 0.0f);
            m_locations[m_target].m_winner->StopThrob(m_times.m_scoreDelay);
        }
        m_step++;
    } else {
        SetState(STATE_END);
    }
}

// 0x802B36B0
void IThink_ProgressMapManager::UpdateEnd(float a_dt)
{
    m_stateTime += a_dt;
    if (m_stateTime >= 3.0f) {
        Finish();
    }
}

// 0x802B36F0
void IThink_ProgressMapManager::Finish()
{
    SetState(STATE_IDLE);
    Restart();
    for (int i = 0; i < ARRAY_SIZE(m_locations); i++) {
        GameObject* object = GetObject(m_locations[i].m_object);
        if (object != 0) {
            static_cast<ProgressMapDisplay*>(object)->m_isEnabled = false;
        }
    }
    Send("Done");
}

// 0x802B3814
void IThink_ProgressMapManager::ShowLeader(int a_index, bool a_visible)
{
    if (m_leaders[a_index][0] != 0) {
        m_leaders[a_index][0]->SetVisible(a_visible);
    }
    if (m_leaders[a_index][1] != 0) {
        m_leaders[a_index][1]->SetVisible(a_visible);
    }
    if (m_leaders[a_index][2] != 0) {
        m_leaders[a_index][2]->SetVisible(a_visible);
    }
}

// 0x802B38C0
void IThink_ProgressMapManager::Restart()
{
    m_location = 0;
    int target;
    FindTarget(m_previewProgress, target);
    GameObject* object = IComponent::m_owner;
    Matrix matrix = object->GetMatrix();
    matrix.pos = m_locations[0].m_position;
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(object->m_frame, &matrix, 0);
    if (target != m_target) {
        m_target = target;
        RebuildWidgets();
    } else {
        if (m_clapper != 0) {
            m_clapper->SetVisible(false);
            m_clapper->SetScale(0.01f, 0.01f, 0.0f, 3);
            if (target % 2 == 1) {
                m_clapper->SetPosition(0.25f, 0.5f, 0.0f, 3);
            } else {
                m_clapper->SetPosition(0.25f, 0.7f, 0.0f, 3);
            }
        }
        if (m_clapperUpper != 0) {
            m_clapperUpper->SetVisible(false);
            m_clapperUpper->SetScale(0.01f, 0.01f, 0.0f, 3);
            m_clapperUpper->SetRotation(-0.7853982f, 0.0f, 3);
        }
        if (m_roleName != 0) {
            m_roleName->SetVisible(false);
        }
        if (m_hostName != 0) {
            m_hostName->SetVisible(false);
        }
        if (m_roleText != 0) {
            m_roleText->SetVisible(false);
        }
        if (m_hostText != 0) {
            m_hostText->SetVisible(false);
        }
        if (m_locations[HERMIT_LOCATION].m_winner != 0) {
            m_locations[HERMIT_LOCATION].m_winner->SetVisible(false);
        }
        if (m_locations[HERMIT_LOCATION].m_roleBackground != 0) {
            m_locations[HERMIT_LOCATION].m_roleBackground->SetVisible(false);
        }
        for (int i = 0; i < ARRAY_SIZE(m_leaders); i++) {
            ShowLeader(i, false);
        }
    }
}

// 0x802B3C78
void IThink_ProgressMapManager::RebuildWidgets()
{
    ClearWidgets();
    for (int i = 0; i < ARRAY_SIZE(m_locations); i++) {
        m_locations[i].m_icon = 0;
        m_locations[i].m_roleBackground = 0;
        m_locations[i].m_winner = 0;
        GameObject* object = GetObject(m_locations[i].m_object);
        if (object != 0) {
            ProgressMapDisplay* display = static_cast<ProgressMapDisplay*>(object);
            if (display->m_displayModule != 0) {
                DisplayLayout* screen = display->GetActiveLayout();
                if (screen != 0) {
                    screen->RemoveAllWidgets();
                    CreateLocationWidgets(i, screen);
                }
            }
        }
    }
}

// 0x802B3D78
void IThink_ProgressMapManager::PlaySound(const char* a_name)
{
    if (g_world != 0) {
        static_cast<SBLevel*>(g_world)->PlaySound(0.0f, a_name, true, false);
    }
}

// 0x802B3DB0
// PMM_Start is real (script); the gmf prefix is made up. Returns the map for the script to wait on.
static int gmfPMM_Start(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(0);
    IThink_ProgressMapManager* progressMap = GetThisProgressMap(a_thread);
    if (progressMap == 0) {
        return GM_EXCEPTION;
    }
    progressMap->Restart();
    progressMap->SetState(IThink_ProgressMapManager::STATE_FLY);
    a_thread->PushUser(progressMap->GetUserObject());
    return GM_OK;
}

static gmFunctionEntry s_PMMLib[] = {
    {"PMM_Start", gmfPMM_Start},
};

// 0x802B3F74
void BindPMMLib(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_PMMLib, ARRAY_SIZE(s_PMMLib));
}

// 0x802B3FA0
static IThink_ProgressMapManager* GetThisProgressMap(gmThread* a_thread)
{
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_PROGRESS_MAP_MANAGER) {
        return 0;
    }
    return static_cast<IThink_ProgressMapManager*>(object->m_think);
}
