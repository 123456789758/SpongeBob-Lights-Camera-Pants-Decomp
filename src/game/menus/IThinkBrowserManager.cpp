// The file name is made up (the original's isn't known).
// The collection browser's mode part: a shelf of trading cards or figurines moved along with the pad,
// where an unlocked entry can be zoomed on and turned. The script parts of the gmf names are real;
// the other names are made up.

#include "game/menus/IThinkBrowserManager.h"
#include "game/menus/IThink_CreditsManager.h"
#include "engine/input/Gamepad.h"
#include "engine/sound/SoundManager.h"
#include "engine/camera/Camera.h"
#include "engine/world/World.h"
#include "engine/math/MatrixUtil.h"
#include "engine/memory/EngineHeap.h"
#include "game/system/SBGame.h"
#include "game/system/SBZone.h"
#include "game/system/GameMain.h"
#include "game/system/SBGameGroup.h"
#include "game/util/RenderMatrix.h"
#include "game/ui/widgets/TextWidget.h"
#include "game/ui/SBDisplayModule.h"
#include "game/ui/SBHUDisplayModule.h"
#include "game/rendering/Viewport.h"
#include "game/ui/OverlayLayout.h"
#include "game/UnlockIds.h"
#include "game/system/GameObjectType.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "engine/macros.h"
#include "engine/objects/parts/MoveHelpers.h"
#if QUICK_MENU_SCROLLING
#include "game/menus/QuickMenuScrolling.h"
#endif

extern gmFunctionEntry s_IThinkBrowserManagerLib[3];

#if FIX_BUGS
// The cutscene figurines: the level has csFig_0 to csFig_8, three rows of three
static const int CS_FIGURINE_COUNT = 9;
#endif

const char* g_headingFont = "sbHeadings.fon";
const char* g_numberFont = "sbpausemenu.fon";
const char* g_browserLayoutName = "Browser";
const char* g_turnSoundName = "sfx_0000_trophy_lp_1";
const char* g_tinyZoomCamera = "CAM_Zoomed_Tiny";
const char* g_smallZoomCamera = "CAM_Zoomed_Small";
const char* g_mediumZoomCamera = "CAM_Zoomed_Medium";
const char* g_largeZoomCamera = "CAM_Zoomed_Large";
const char* g_scZoomCamera = "CAM_Zoomed_SC";

// Defined here, before the classes that hold a Vector3
inline Vector3::Vector3() {}

static inline Camera* GetViewCamera() {
    Viewport* view = g_viewportManager->GetFirstViewport();
    return view != 0 ? view->GetCamera() : 0;
}

// a_flag: which of the game's four flags (1 bronze, 2 silver, 3 gold)
static inline unsigned char IsAwardUnlocked(int a_game, int a_flag) {
    Unlocks& awards = g_gameData->m_unlocks;
#if AVOID_UB
    // the four flags are separate members, not an array: read the record's bytes
    return awards.IsValidGame(a_game)
               ? reinterpret_cast<const unsigned char*>(&awards.m_games[a_game])[a_flag]
               : 0;
#else
    return awards.IsValidGame(a_game) ? (&awards.m_games[a_game].m_unlocked)[a_flag] : 0;
#endif
}

// Replaces a matrix's scale
static inline void SetMatrixScale(RwMatrixTag* a_matrix, float a_scaleX, float a_scaleY, float a_scaleZ) {
    TransformRemoveScale(reinterpret_cast<Transform*>(a_matrix), 0);
    ScaleAxes(*a_matrix, a_scaleX, a_scaleY, a_scaleZ);
}

// Sizes the spotlight for an entry of the given scale
static inline void FitSpotlight(RwMatrixTag* a_matrix, const Vector3& a_scale) {
    SetMatrixScale(a_matrix, 0.7f * a_scale.x, 0.7f * a_scale.y, 1.0f);
}

// 0x802A6F78
IThinkBrowserManager::IThinkBrowserManager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
    m_firstUnlocked = -1;
    m_selected = 0;
#if QUICK_MENU_SCROLLING
    m_moveTime = BROWSER_MOVE_TIME;
#else
    m_moveTime = 0.5f;
#endif
    m_isMoving = false;
    m_moveTimer = 0.0f;
    m_isZoomingIn = false;
    m_isZoomingOut = false;
    m_isZoomedIn = false;
    m_canLeave = true;
    unk20C = 0.0f;
    unk210 = 0.0f;
    unk214 = 0.0f;
    unk218 = 0.0f;
    unk21C = 0.0f;
    unk220 = 0.0f;
    m_zoomTimer = 0.0f;
    m_zoomFraction = 0.0f;
    m_header = 0;
    m_numberText = 0;
    m_turnedObject = 0;
    m_isPadTurning = false;
    m_firstNumber = 0;
    m_spotlight = 0;
    unk244 = false;
    m_screen = 0;
    m_turnSound = 0;
    m_hud = 0;
    unk269 = false;
    m_isAutoTurning = true;
    m_unlockedColor.m_red = 0xFF;
    m_unlockedColor.m_green = 0xF2;
    m_unlockedColor.m_blue = 0;
    m_unlockedColor.m_alpha = 0xFF;
    m_lockedColor.m_red = 0xF9;
    m_lockedColor.m_green = 0x7C;
    m_lockedColor.m_blue = 0x21;
    m_lockedColor.m_alpha = 0xFF;
    m_turnAngle = 0.0f;
    m_turnBackStep = 0.0f;
    m_isInputEnabled = false;
}

// 0x802A70A0
IThinkBrowserManager::~IThinkBrowserManager() {
    DeleteEntries();
}

// 0x802A7128
IThinkBrowserManager* CreateIThinkBrowserManager(GameObject* a_object, BrowserManagerData* a_data) {
    IThinkBrowserManager* part =
        static_cast<IThinkBrowserManager*>(MemAlloc(sizeof(IThinkBrowserManager), 0));
    new (part) IThinkBrowserManager;
    part->SetOwner(a_object);
    switch (a_data->m_collection) {
    case COLLECTION_CARDS:
        part->m_collection = COLLECTION_CARDS;
        break;
    case COLLECTION_FIGURINES:
        part->m_collection = COLLECTION_FIGURINES;
        break;
    case COLLECTION_CS_FIGURINES:
        part->m_collection = COLLECTION_CS_FIGURINES;
        break;
    }
    BindIThinkBrowserManagerLib(g_scriptMachine);
    return part;
}

// 0x802A71E8
void IThinkBrowserManager::Release() {
    this->~IThinkBrowserManager();
    MemFree(this);
#if !AVOID_UB && !FIX_BUGS
    //! @bug: runs on freed memory (the destructor already deleted the entries, so it finds none)
    DeleteEntries();
#endif
}

// 0x802A7234
bool IThinkBrowserManager::Activate() {
    return true;
}

// 0x802A723C
void IThinkBrowserManager::PerformInit() {
    m_hud = GetHUD();
    m_screen = m_hud->AddLayout(g_browserLayoutName, String::EmptyString());
    if (m_screen == 0) {
        return;
    }
    m_screen->m_displayModule = m_hud;
    m_screen->m_enterTransition = 1;
    m_screen->m_exitTransition = 2;
    m_screen->m_justify = JT_MIDDLE_CENTER;
    {
        String text;
        m_firstNumber = 0;
        if (m_collection == COLLECTION_FIGURINES) {
            m_firstNumber = 0x32;
        }
        if (m_collection == COLLECTION_CS_FIGURINES) {
            m_firstNumber = 0x64;
        }
        CreateEntries();
        m_hud->SetActiveLayout(g_browserLayoutName);
        m_header = static_cast<TextWidget*>(m_screen->AddWidget("cardsHeader", WT_TEXT, -1));
        if (m_header != 0) {
            text.Format("%i-%i", 0x3ED, m_firstNumber + 0x28);
            m_header->m_justify = JT_TOP_CENTER;
            m_header->m_useLayout = false;
            m_header->SetPosition(0.5f, 0.05f, 0.0f, 3);
            m_header->SetFont(g_headingFont);
            m_header->SetTextId(text);
            m_header->SetScale(2.0f, 2.0f, 0.0f, 3);
            m_header->SetVisible(true);
        }
        m_numberText = static_cast<TextWidget*>(m_screen->AddWidget("cardText", WT_TEXT, -1));
        if (m_numberText != 0) {
            if (m_firstUnlocked == -1) {
                m_firstUnlocked = 0;
            }
            // Locked entries show 99
            text.Format("%i-%i", 0x3ED,
                        m_entries[m_firstUnlocked]->m_isUnlocked ? m_firstUnlocked + 1 + m_firstNumber : 0x63);
            m_numberText->m_justify = JT_BOTTOM_CENTER;
            m_numberText->m_useLayout = false;
            m_numberText->SetPosition(0.5f, 0.925f, 0.0f, 3);
            m_numberText->SetFont(g_numberFont);
            m_numberText->SetTextId(text);
            if (!m_entries.m_data[m_firstUnlocked]->m_isUnlocked) {
                m_numberText->SetRGB(&m_lockedColor, 0.0f);
            } else {
                m_numberText->SetRGB(&m_unlockedColor, 0.0f);
            }
            m_numberText->m_style = 4;
            m_numberText->SetCharSpacing(2);
            SetLineSpacing(m_numberText, 0.3f);
            m_numberText->SetVisible(true);
        }
        m_screen->m_visible = true;
    }
    m_spotlight = IComponent::m_owner->m_world->FindObject("Spotlight_Mask");
    String name;
    String prefix;
    switch (m_collection) {
    case COLLECTION_FIGURINES:
        prefix = "DUM_Figurine_";
        break;
    case COLLECTION_CARDS:
        prefix = "DUM_Card_";
        break;
    case COLLECTION_CS_FIGURINES:
        prefix = "DUM_csFig_";
        break;
    }
    name.Format("%s%i", prefix.CStr(), m_firstUnlocked);
    Vector3 position(0.0f, 0.0f, 0.0f);
    GameObject* dummy = IComponent::m_owner->m_world->FindObject(name.CStr());
    RenderMatrix dummyMatrix;
    if (dummy != 0) {
        dummyMatrix = GetRenderMatrix(dummy);
        position = dummyMatrix.m_matrix.pos;
    }
    if (m_spotlight != 0) {
        RenderMatrix matrix = GetRenderMatrix(m_spotlight);
        Vector3 scale;
        MatrixGetScale(&dummyMatrix.m_matrix, &scale);
        Vector3 spotlightPosition(0.5f + position.x, position.y, position.z);
        SetMatrixPos(matrix.m_matrix, spotlightPosition);
        ScaleAxes(matrix.m_matrix, 0.7f * scale.x, 0.7f * scale.y, 1.0f);
        PlaceObject(m_spotlight, &matrix.m_matrix);
    }
    if (sqrtf(position.LengthSquared()) > 0.0f) {
        ShowNearbyEntries(&position);
    }
    m_selected = m_firstUnlocked;
}

// 0x802A7A44
void IThinkBrowserManager::Update(float a_dt) {
    if (!m_isInputEnabled) {
        return;
    }
    m_isPadTurning = false;
    if (m_isMoving) {
        m_moveTimer += a_dt;
        if (m_moveTimer >= m_moveTime) {
            m_isMoving = false;
            m_moveTimer = 0.0f;
        }
    } else if (!m_isZoomingIn && !m_isZoomingOut && !m_isMoving) {
        Camera* camera = GetViewCamera();
        MenuNav nav = g_menuNav;  // m_direction: 1 up, 2 down, 3 left, 4 right
        if (camera != 0 && (!m_isZoomedIn || (m_isZoomedIn && m_collection == COLLECTION_FIGURINES) ||
                            (m_isZoomedIn && m_collection == COLLECTION_CS_FIGURINES))) {
            bool moved = false;
            if (m_collection == COLLECTION_CARDS) {
                if (nav.m_direction == 4) {
                    if (m_selected != 9 && m_selected != 0x12 && m_selected != 0x1B) {
                        moved = true;
                        m_selected++;
                    }
                } else if (nav.m_direction == 3) {
                    if (m_selected != 0 && m_selected != 0xA && m_selected != 0x13) {
                        moved = true;
                        m_selected--;
                    }
                } else if (nav.m_direction == 1 && m_selected > 9) {
                    if (m_selected >= 0xA && m_selected <= 0xD) {
                        moved = true;
                        m_selected -= 0xA;
                    } else if (m_selected >= 0xE && m_selected <= 0x1B) {
                        moved = true;
                        m_selected -= 9;
                    }
                } else if (nav.m_direction == 2 && m_selected < 0x13) {
                    if (m_selected >= 0 && m_selected <= 4) {
                        moved = true;
                        m_selected += 0xA;
                    } else if (m_selected >= 5 && m_selected <= 0x12) {
                        moved = true;
                        m_selected += 9;
                    }
                }
            } else if (!m_isZoomedIn && m_collection == COLLECTION_FIGURINES) {
                if (nav.m_direction == 4 && m_selected != 2 && m_selected != 6 && m_selected != 0xB &&
                    m_selected != 0x13 &&
                    m_selected < 0x1A) {
                    if (m_selected == 0xD) {
                        moved = true;
                        m_selected = 0xB;
                    } else if (m_selected < 0x1B) {
                        moved = true;
                        m_selected++;
                    }
                } else if (nav.m_direction == 3 && m_selected > 0 && m_selected != 3 && m_selected != 7 &&
                           m_selected != 0xE && m_selected != 0x14) {
                    if (m_selected == 0xC) {
                        moved = true;
                        m_selected = 7;
                    } else if (m_selected > 0) {
                        moved = true;
                        m_selected--;
                    }
                } else if (nav.m_direction == 1) {
                    int step = GetStepUp();
                    moved = true;
                    m_selected += step;
                } else if (nav.m_direction == 2) {
                    int step = GetStepDown();
                    moved = true;
                    m_selected += step;
                }
            } else if (!m_isZoomedIn && m_collection == COLLECTION_CS_FIGURINES) {
                if (nav.m_direction == 4 && m_selected != 2 && m_selected != 5 && m_selected != 8) {
                    moved = true;
                    m_selected++;
                } else if (nav.m_direction == 3 && m_selected != 6 && m_selected != 3 && m_selected != 0) {
                    moved = true;
                    m_selected--;
                } else if (nav.m_direction == 1 && m_selected != 0 && m_selected != 1 && m_selected != 2) {
                    moved = true;
                    m_selected -= 3;
                } else if (nav.m_direction == 2 && m_selected != 6 && m_selected != 7 && m_selected != 8) {
                    moved = true;
                    m_selected += 3;
                }
            } else if (m_isZoomedIn && (m_collection == COLLECTION_FIGURINES ||
                                        m_collection == COLLECTION_CS_FIGURINES)) {
                bool turned = false;
                if (nav.m_direction == 4) {
                    RenderMatrix matrix = GetRenderMatrix(m_turnedObject);
                    TurnAboutY(matrix.m_matrix, 0.05f);
                    m_turnAngle += 0.05f;
                    PlaceObject(m_turnedObject, &matrix.m_matrix);
                    m_isPadTurning = true;
                    turned = true;
                    m_isAutoTurning = false;
                } else if (nav.m_direction == 3) {
                    RenderMatrix matrix = GetRenderMatrix(m_turnedObject);
                    TurnAboutY(matrix.m_matrix, -0.05f);
                    m_turnAngle -= 0.05f;
                    PlaceObject(m_turnedObject, &matrix.m_matrix);
                    m_isPadTurning = true;
                    turned = true;
                    m_isAutoTurning = false;
                } else {
                    m_isPadTurning = false;
                }
                if (!m_isAutoTurning) {
                    if (turned) {
                        if (m_turnSound == 0) {
                            m_turnSound = IComponent::m_owner->GetOrCreateSound()
                                         ->Play(g_turnSoundName, false, 0.0f);
                        }
                    } else if (m_turnSound != 0) {
                        m_turnSound->Stop(0.0f, false);
                        m_turnSound = 0;
                    }
                }
            }
            if (moved) {
                String name;
                String prefix;
                switch (m_collection) {
                case COLLECTION_FIGURINES:
                    prefix = "DUM_Figurine_";
                    break;
                case COLLECTION_CARDS:
                    prefix = "DUM_Card_";
                    break;
                case COLLECTION_CS_FIGURINES:
                    prefix = "DUM_csFig_";
                    break;
                }
                name.Format("%s%i", prefix.CStr(), m_selected);
                GameObject* dummy =
                    IComponent::m_owner->m_world->FindObject(name.CStr());
                camera->TrackOnly(dummy, 1.0f);
                Matrix dummyMatrix = dummy->m_frame->modelling;
                Vector3 scale(0.0f, 0.0f, 0.0f);
                MatrixGetScale(&dummyMatrix, &scale);
                m_isMoving = true;
                m_moveTimer = 0.0f;
                int number;
                if (m_entries.m_data[m_selected]->m_isUnlocked) {
                    number = m_selected + m_firstNumber + 1;
                    GetHUD()->m_overlay->SetOverlayStyle(OT_BROWSE_BACK_ZOOMIN);
                    m_numberText->SetRGB(&m_unlockedColor, 0.0f);
                } else {
                    number = 0x63;
                    GetHUD()->m_overlay->SetOverlayStyle(OT_BROWSE_BACK);
                    m_numberText->SetRGB(&m_lockedColor, 0.0f);
                }
                String text;
                text.Format("%i-%i", 0x3ED, number);
                m_numberText->SetTextId(text);
                GameObject* object = GetObject(m_entries.m_data[m_selected]->m_object);
                if (object != 0) {
                    Matrix objectMatrix = object->m_frame->modelling;
                    Vector3 position = objectMatrix.pos;
                    RenderMatrix matrix = GetRenderMatrix(m_spotlight);
                    if (m_selected == 9 && m_collection == COLLECTION_FIGURINES) {
                        SetMatrixPos(matrix.m_matrix, Vector3(0.7f + position.x, position.y, position.z));
                    } else {
                        SetMatrixPos(matrix.m_matrix, Vector3(0.5f + position.x, position.y, position.z));
                    }
                    FitSpotlight(&matrix.m_matrix, scale);
                    PlaceObject(m_spotlight, &matrix.m_matrix);
                    ShowNearbyEntries(&position);
                }
            }
        }
        if (g_menuNav.IsBitSet(MENU_SELECT) && !m_isZoomedIn && m_entries.m_data[m_selected]->m_isUnlocked) {
            m_canLeave = false;
            Viewport* zoomView = g_viewportManager->GetFirstViewport();
            const char* cameraName = "";
            cameraName = "CAM_Zoomed";
            if (m_collection == COLLECTION_FIGURINES) {
                switch (GetZoomSize(m_selected)) {
                case 0:
                    cameraName = g_mediumZoomCamera;
                    break;
                case ZOOM_TINY:
                    cameraName = g_tinyZoomCamera;
                    break;
                case ZOOM_SMALL:
                    cameraName = g_smallZoomCamera;
                    break;
                case ZOOM_MEDIUM:
                    cameraName = g_mediumZoomCamera;
                    break;
                case ZOOM_LARGE:
                    cameraName = g_largeZoomCamera;
                    break;
                default:
                    cameraName = g_mediumZoomCamera;
                    break;
                }
            }
            if (m_collection == COLLECTION_CARDS && UsesSCCamera(m_selected)) {
                cameraName = g_scZoomCamera;
            }
            zoomView->PushCamera(static_cast<Camera*>(
                                      IComponent::m_owner->m_world->FindObject(cameraName)),
                                 false, 0.5f);
            m_isZoomingIn = true;
            m_canLeave = false;
            if (m_collection == COLLECTION_FIGURINES || m_collection == COLLECTION_CS_FIGURINES) {
                GetHUD()->m_overlay->SetOverlayStyle(OT_ROTATE_ZOOMOUT);
            } else {
                GetHUD()->m_overlay->SetOverlayStyle(OT_ZOOMOUT);
            }
        }
        if (g_menuNav.IsBitSet(MENU_BACK)) {
            if (m_isZoomedIn) {
                g_viewportManager->GetFirstViewport()->CameraPop(0.5f);
                m_isZoomingOut = true;
                m_isZoomedIn = false;
                if (m_collection == COLLECTION_FIGURINES || m_collection == COLLECTION_CS_FIGURINES) {
                    ComputeTurnBackStep();
                }
            }
            if (m_canLeave) {
                Leave();
            }
        }
    } else if (m_isZoomingIn || m_isZoomingOut) {
        m_zoomTimer += a_dt;
        m_zoomFraction = m_zoomTimer / 0.5f;
        Viewport* view = g_viewportManager->GetFirstViewport();
        if (view != 0) {
            view->GetCamera();
        }
        if (m_isZoomingOut &&
            (m_collection == COLLECTION_FIGURINES || m_collection == COLLECTION_CS_FIGURINES) &&
            m_turnedObject != 0) {
            RenderMatrix matrix = GetRenderMatrix(m_turnedObject);
            TurnAboutY(matrix.m_matrix, m_turnBackStep);
            PlaceObject(m_turnedObject, &matrix.m_matrix);
        }
        if (m_zoomFraction >= 1.0f) {
            m_zoomFraction = 0.0f;
            m_zoomTimer = 0.0f;
            if (m_isZoomingIn) {
                m_isZoomedIn = true;
                m_isZoomingIn = false;
                String none("");
                m_header->SetText(none.CStr());
                m_numberText->SetText(none.CStr());
                if (m_collection == COLLECTION_FIGURINES || m_collection == COLLECTION_CS_FIGURINES) {
                    m_isAutoTurning = true;
                }
            }
            if (m_isZoomingOut) {
                m_isZoomingOut = false;
                m_canLeave = true;
                String text;
                text.Format("%i-%i", 0x3ED, m_firstNumber + 0x28);
                m_header->SetTextId(text);
                int number;
                if (m_entries.m_data[m_selected]->m_isUnlocked) {
                    number = m_selected + m_firstNumber + 1;
                    GetHUD()->m_overlay->SetOverlayStyle(OT_BROWSE_BACK_ZOOMIN);
                } else {
                    number = 0x63;
                    GetHUD()->m_overlay->SetOverlayStyle(OT_BROWSE_BACK);
                }
                text.Format("%i-%i", 0x3ED, number);
                m_numberText->SetTextId(text);
                m_turnAngle = 0.0f;
            }
        }
    }
    if (m_isZoomedIn && (m_collection == COLLECTION_FIGURINES || m_collection == COLLECTION_CS_FIGURINES)) {
        BrowserEntry* entry = m_entries.m_data[m_selected];
        if (entry->m_isUnlocked && !m_isPadTurning && m_isAutoTurning) {
            m_turnedObject = GetObject(entry->m_object);
            RenderMatrix matrix = GetRenderMatrix(m_turnedObject);
            TurnAboutY(matrix.m_matrix, 0.025f);
            m_turnAngle += 0.025f;
            PlaceObject(m_turnedObject, &matrix.m_matrix);
            if (m_turnSound == 0) {
                m_turnSound = IComponent::m_owner->GetOrCreateSound()
                             ->Play(g_turnSoundName, false, 0.0f);
            }
        }
    }
    if (m_canLeave && (m_collection == COLLECTION_FIGURINES || m_collection == COLLECTION_CS_FIGURINES)) {
        if (m_turnSound != 0) {
            m_turnSound->Stop(0.0f, false);
            m_turnSound = 0;
        }
    }
}

// 0x802A8F08
// Also points the camera at the first unlocked entry
void IThinkBrowserManager::CreateEntries() {
    int count;
    switch (m_collection) {
    case COLLECTION_CARDS:
        count = ARRAY_SIZE(m_cardAwards);
        FillCardAwards();
        break;
    case COLLECTION_FIGURINES:
        count = ARRAY_SIZE(m_figurineAwards);
        FillFigurineAwards();
        break;
    case COLLECTION_CS_FIGURINES:
        //! @bug: makes no entries, so PerformInit would read entry 0 through the empty list's null
        //! pointer. Nothing uses this: only mg_1007 has this collection, its menu button is made for
        //! "PS2" alone (GetConsoleType says "GC"), and the list of levels has no mg_1007.
#if FIX_BUGS
        count = CS_FIGURINE_COUNT;
        break;
#else
        return;
#endif
    }
    for (int i = 0; i < count; i++) {
        BrowserEntry* entry = CreateEntry(i);
        m_entries.Add(entry);
        if (m_firstUnlocked == -1 && entry->m_isUnlocked) {
            m_firstUnlocked = i;
        }
    }
    Camera* camera = GetViewCamera();
    String name;
    String prefix;
    switch (m_collection) {
    case COLLECTION_FIGURINES:
        prefix = "DUM_Figurine_";
        break;
    case COLLECTION_CARDS:
        prefix = "DUM_Card_";
        break;
    case COLLECTION_CS_FIGURINES:
        prefix = "DUM_csFig_";
        break;
    }
    name.Format("%s%i", prefix.CStr(), m_firstUnlocked);
    camera->TrackOnly(IComponent::m_owner->m_world->FindObject(name.CStr()), 1.0f);
}

// 0x802A9124
void IThinkBrowserManager::DeleteEntries() {
    while (GetEntryCount() > 0) {
        BrowserEntry* entry = m_entries.m_data[0];
        GameObject* object = GetObject(entry->m_object);
        m_entries.RemoveAt(0);
        delete entry;
        if (object != 0) {
            object->Destroy();
        }
    }
}

// Stand-in for stripped code: its strings come before "Card_" in the pool. What it did is a guess.
GameObject* CreateFigurine(World* a_world, int a_index) {
    String name;
    name.Format("%s%i", "Figurine_", a_index + 1);
    GameObject* object = a_world->CreateObject(name.CStr(), 0, "zpw", false);
    if (object == 0) {
        object = a_world->CreateObject("Unattained_Card", 0, "zpw", false);
    }
    return object;
}

// 0x802A91F4
// The object is put where its DUM_ object is
BrowserEntry* IThinkBrowserManager::CreateEntry(int a_index) {
    World* world = IComponent::m_owner->m_world;
    BrowserEntry* entry = new BrowserEntry;
    entry->m_isUnlocked = false;
    const char* game;
    int award;
    switch (m_collection) {
    case COLLECTION_CARDS: {
        const BrowserAward& item = m_cardAwards[a_index];
        game = item.m_game;
        award = item.m_award;
        break;
    }
    case COLLECTION_FIGURINES: {
        const BrowserAward& item = m_figurineAwards[a_index];
        game = item.m_game;
        award = item.m_award;
        break;
    }
    case COLLECTION_CS_FIGURINES:
        entry->m_isUnlocked = true;
        break;
    }
    if (m_collection != COLLECTION_CS_FIGURINES) {
        int index = GetMiniGameIndex(game);
        switch (award) {
        case AWARD_BRONZE:
            if (IsAwardUnlocked(index, 1)) {
                entry->m_isUnlocked = true;
            }
            break;
        case AWARD_SILVER:
            if (IsAwardUnlocked(index, 2)) {
                entry->m_isUnlocked = true;
            }
            break;
        case AWARD_GOLD:
            if (IsAwardUnlocked(index, 3)) {
                entry->m_isUnlocked = true;
            }
            break;
        }
    }
    String prefix;
    switch (m_collection) {
    case COLLECTION_CARDS:
        prefix = "Card_";
        break;
    case COLLECTION_FIGURINES:
        prefix = "Figurine_";
        break;
    case COLLECTION_CS_FIGURINES:
        prefix = "csFig_";
        break;
    }
    String name;
    int number = a_index;
    if (m_collection == COLLECTION_FIGURINES) {
        number = a_index + 1;
    }
    if (entry->m_isUnlocked) {
        name.Format("%s%i", prefix.CStr(), number);
    } else {
        name = "Unattained_Card";
    }
    GameObject* object;
    if (m_collection == COLLECTION_CS_FIGURINES) {
        if (strcmp(name.CStr(), "Unattained_Card") == 0) {
            object = world->CreateObject(name.CStr(), 0, "zpw", false);
        } else {
            object = world->FindObject(name.CStr());
        }
    } else {
        object = world->CreateObject(name.CStr(), 0, "zpw", false);
    }
    if (object != 0) {
        entry->m_object = object->m_handle;
    }
    if (entry != 0) {
        String dummyName;
        String dummyPrefix("DUM_");
        dummyName.Format("%s%s%i", dummyPrefix.CStr(), prefix.CStr(), a_index);
        GameObject* dummy = world->FindObject(dummyName.CStr());
        if (dummy != 0) {
            Matrix dummyMatrix = dummy->m_frame->modelling;
            Vector3 position = dummyMatrix.pos;
            if (object != 0) {
                RenderMatrix matrix = GetRenderMatrix(object);
                SetMatrixPos(matrix.m_matrix, position);
                PlaceObject(object, &matrix.m_matrix);
            }
        }
    }
    return entry;
}

// 0x802A9750
int IThinkBrowserManager::GetStepUp() {
    int step = 0;
    if (m_selected < 4 || m_selected == 6) {
        return 0;
    }
    if (m_selected >= 0x14 && m_selected <= 0x19) {
        return -6;
    }
    switch (m_selected) {
    case 4:
        return -4;
    case 5:
        return -3;
    case 7:
        return -4;
    case 8:
        return -4;
    case 9:
        return -8;
    case 10:
        return -5;
    case 11:
        return -5;
    case 12:
        return -4;
    case 13:
        return -3;
    case 14:
        return -7;
    case 15:
        return -3;
    case 16:
        return -7;
    case 17:
        return -8;
    case 18:
        return -5;
    case 19:
        return -8;
    case 26:
        step = -7;
    case 6:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
        break;
    }
    return step;
}

// 0x802A982C
int IThinkBrowserManager::GetStepDown() {
    int step = 0;
    if (m_selected > 0x13) {
        return 0;
    }
    if (m_selected <= 0x13 && m_selected > 0xE) {
        return 7;
    }
    switch (m_selected) {
    case 0:
        return 4;
    case 1:
        return 8;
    case 2:
        return 3;
    case 3:
        return 4;
    case 4:
        return 4;
    case 5:
        return 5;
    case 6:
        return 5;
    case 7:
        return 7;
    case 8:
        return 4;
    case 9:
        return 7;
    case 10:
        return 3;
    case 11:
        return 8;
    case 12:
        return 3;
    case 13:
        return 5;
    case 14:
        step = 6;
        break;
    }
    return step;
}

// 0x802A98F0
void IThinkBrowserManager::ShowNearbyEntries(const Vector3* a_position) {
    if (GetEntryCount() > 0) {
        for (int i = 0; i < GetEntryCount(); i++) {
            GameObject* object = GetObject(m_entries[i]->m_object);
            if (object != 0) {
                Matrix matrix = object->m_frame->modelling;
                if (sqrtf((*a_position - matrix.pos).LengthSquared()) > 3.0f) {
                    object->RemoveFromGlobalList(false);
                } else {
                    object->AddToGlobalList(false);
                }
            }
        }
    }
}

// 0x802A9B5C
void IThinkBrowserManager::FillCardAwards() {
    m_cardAwards[0].m_game = "mg_0010";
    m_cardAwards[0].m_award = AWARD_GOLD;
    m_cardAwards[1].m_game = "mg_0044";
    m_cardAwards[1].m_award = AWARD_BRONZE;
    m_cardAwards[2].m_game = "mg_0017";
    m_cardAwards[2].m_award = AWARD_SILVER;
    m_cardAwards[3].m_game = "mg_0032";
    m_cardAwards[3].m_award = AWARD_SILVER;
    m_cardAwards[4].m_game = "mg_0003";
    m_cardAwards[4].m_award = AWARD_SILVER;
    m_cardAwards[5].m_game = "mg_0042";
    m_cardAwards[5].m_award = AWARD_GOLD;
    m_cardAwards[6].m_game = "mg_0032";
    m_cardAwards[6].m_award = AWARD_BRONZE;
    m_cardAwards[7].m_game = "mg_0017";
    m_cardAwards[7].m_award = AWARD_BRONZE;
    m_cardAwards[8].m_game = "mg_0026";
    m_cardAwards[8].m_award = AWARD_GOLD;
    m_cardAwards[9].m_game = "mg_0010";
    m_cardAwards[9].m_award = AWARD_BRONZE;
    m_cardAwards[10].m_game = "mg_0043";
    m_cardAwards[10].m_award = AWARD_GOLD;
    m_cardAwards[11].m_game = "mg_0026";
    m_cardAwards[11].m_award = AWARD_SILVER;
    m_cardAwards[12].m_game = "mg_0044";
    m_cardAwards[12].m_award = AWARD_SILVER;
    m_cardAwards[13].m_game = "mg_0044";
    m_cardAwards[13].m_award = AWARD_GOLD;
    m_cardAwards[14].m_game = "mg_0042";
    m_cardAwards[14].m_award = AWARD_BRONZE;
    m_cardAwards[15].m_game = "mg_0013";
    m_cardAwards[15].m_award = AWARD_SILVER;
    m_cardAwards[16].m_game = "mg_0003";
    m_cardAwards[16].m_award = AWARD_GOLD;
    m_cardAwards[17].m_game = "mg_0003";
    m_cardAwards[17].m_award = AWARD_BRONZE;
    m_cardAwards[18].m_game = "mg_0010";
    m_cardAwards[18].m_award = AWARD_SILVER;
    m_cardAwards[19].m_game = "mg_0026";
    m_cardAwards[19].m_award = AWARD_BRONZE;
    m_cardAwards[20].m_game = "mg_0008";
    m_cardAwards[20].m_award = AWARD_GOLD;
    m_cardAwards[21].m_game = "mg_0017";
    m_cardAwards[21].m_award = AWARD_GOLD;
    m_cardAwards[22].m_game = "mg_0013";
    m_cardAwards[22].m_award = AWARD_BRONZE;
    m_cardAwards[23].m_game = "mg_0043";
    m_cardAwards[23].m_award = AWARD_SILVER;
    m_cardAwards[24].m_game = "mg_0013";
    m_cardAwards[24].m_award = AWARD_GOLD;
    m_cardAwards[25].m_game = "mg_0032";
    m_cardAwards[25].m_award = AWARD_GOLD;
    m_cardAwards[26].m_game = "mg_0043";
    m_cardAwards[26].m_award = AWARD_BRONZE;
    m_cardAwards[27].m_game = "mg_0042";
    m_cardAwards[27].m_award = AWARD_SILVER;
}

// 0x802A9C98
void IThinkBrowserManager::FillFigurineAwards() {
    m_figurineAwards[0].m_game = "mg_0001";
    m_figurineAwards[0].m_award = AWARD_GOLD;
    m_figurineAwards[1].m_game = "mg_0005";
    m_figurineAwards[1].m_award = AWARD_GOLD;
    m_figurineAwards[2].m_game = "mg_0012";
    m_figurineAwards[2].m_award = AWARD_GOLD;
    m_figurineAwards[3].m_game = "mg_0002";
    m_figurineAwards[3].m_award = AWARD_GOLD;
    m_figurineAwards[4].m_game = "mg_0002";
    m_figurineAwards[4].m_award = AWARD_BRONZE;
    m_figurineAwards[5].m_game = "mg_0012";
    m_figurineAwards[5].m_award = AWARD_BRONZE;
    m_figurineAwards[6].m_game = "mg_0011";
    m_figurineAwards[6].m_award = AWARD_GOLD;
    m_figurineAwards[7].m_game = "mg_0036";
    m_figurineAwards[7].m_award = AWARD_GOLD;
    m_figurineAwards[8].m_game = "mg_0027";
    m_figurineAwards[8].m_award = AWARD_BRONZE;
    m_figurineAwards[9].m_game = "mg_0046";
    m_figurineAwards[9].m_award = AWARD_GOLD;
    m_figurineAwards[10].m_game = "mg_0005";
    m_figurineAwards[10].m_award = AWARD_BRONZE;
    m_figurineAwards[11].m_game = "mg_0019";
    m_figurineAwards[11].m_award = AWARD_GOLD;
    m_figurineAwards[12].m_game = "mg_0001";
    m_figurineAwards[12].m_award = AWARD_BRONZE;
    m_figurineAwards[13].m_game = "mg_0036";
    m_figurineAwards[13].m_award = AWARD_BRONZE;
    m_figurineAwards[14].m_game = "mg_0027";
    m_figurineAwards[14].m_award = AWARD_GOLD;
    m_figurineAwards[15].m_game = "mg_0002";
    m_figurineAwards[15].m_award = AWARD_SILVER;
    m_figurineAwards[16].m_game = "mg_0001";
    m_figurineAwards[16].m_award = AWARD_SILVER;
    m_figurineAwards[17].m_game = "mg_0005";
    m_figurineAwards[17].m_award = AWARD_SILVER;
    m_figurineAwards[18].m_game = "mg_0012";
    m_figurineAwards[18].m_award = AWARD_SILVER;
    m_figurineAwards[19].m_game = "mg_0097";
    m_figurineAwards[19].m_award = AWARD_GOLD;
    m_figurineAwards[20].m_game = "mg_0011";
    m_figurineAwards[20].m_award = AWARD_BRONZE;
    m_figurineAwards[21].m_game = "mg_0019";
    m_figurineAwards[21].m_award = AWARD_SILVER;
    m_figurineAwards[22].m_game = "mg_0036";
    m_figurineAwards[22].m_award = AWARD_SILVER;
    m_figurineAwards[23].m_game = "mg_0027";
    m_figurineAwards[23].m_award = AWARD_SILVER;
    m_figurineAwards[24].m_game = "mg_0097";
    m_figurineAwards[24].m_award = AWARD_SILVER;
    m_figurineAwards[25].m_game = "mg_0011";
    m_figurineAwards[25].m_award = AWARD_SILVER;
    m_figurineAwards[26].m_game = "mg_0019";
    m_figurineAwards[26].m_award = AWARD_BRONZE;
}

// 0x802A9DD8
void IThinkBrowserManager::Leave() {
    DeleteEntries();
    SetNextLevel(0);
}

// 0x802A9EB0
int IThinkBrowserManager::GetZoomSize(int a_index) {
    static const int s_tinyFigurines[8] = {4, 5, 8, 10, 12, 13, 20, 26};
    static const int s_smallFigurines[9] = {15, 16, 17, 18, 21, 22, 23, 24, 25};
    if (a_index == 9) {
        return ZOOM_LARGE;
    }
    for (int k = 0; k < ARRAY_SIZE(s_tinyFigurines); k++) {
        if (a_index == s_tinyFigurines[k]) {
            return ZOOM_TINY;
        }
    }
    for (int k = 0; k < ARRAY_SIZE(s_smallFigurines); k++) {
        if (a_index == s_smallFigurines[k]) {
            return ZOOM_SMALL;
        }
    }
    return ZOOM_MEDIUM;
}

// 0x802AA024
bool IThinkBrowserManager::UsesSCCamera(int a_index) {
    static const int s_scCards[6] = {14, 16, 18, 21, 24, 26};
    for (int k = 0; k < ARRAY_SIZE(s_scCards); k++) {
        if (a_index == s_scCards[k]) {
            return true;
        }
    }
    return false;
}

// 0x802AA0A8
// Turns the entry back to the front over the zoom out
void IThinkBrowserManager::ComputeTurnBackStep() {
    m_turnAngle = fmod(m_turnAngle, 6.2831855f);
    bool forwards = false;
    if ((m_turnAngle > 0.0f && m_turnAngle > 3.1415927f) ||
        (m_turnAngle < 0.0f && fabsf(m_turnAngle) < 3.1415927f)) {
        forwards = true;
    }
    float angle;
    if (forwards) {
        if (m_turnAngle < 0.0f) {
            angle = fabsf(m_turnAngle);
        } else {
            angle = 6.2831855f - m_turnAngle;
        }
    } else {
        if (m_turnAngle > 0.0f) {
            angle = m_turnAngle;
        } else {
            angle = 6.2831855f - fabsf(m_turnAngle);
        }
    }
    m_turnBackStep = angle / 0.5f / 60.0f;
    if (!forwards) {
        m_turnBackStep *= -1.0f;
    }
}

static inline IThinkBrowserManager* GetThisBrowser(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_BROWSER_MANAGER) {
        return 0;
    }
    return static_cast<IThinkBrowserManager*>(object->m_think);
}

// 0x802AA1AC
// Named after their script functions (real); the gmf prefix is made up
int gmfIThinkBrowserManager_PerformInit(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThinkBrowserManager* part = GetThisBrowser(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->PerformInit();
    return GM_OK;
}

// 0x802AA250
int gmfIThinkBrowserManager_PerformOverlayShow(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThinkBrowserManager* part = GetThisBrowser(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    BrowserEntry* entry = part->m_entries.m_data[part->m_firstUnlocked];
    if (entry != 0) {
        if (entry->m_isUnlocked) {
            GetHUD()->m_overlay->SetOverlayStyle(OT_BROWSE_BACK_ZOOMIN);
        } else {
            GetHUD()->m_overlay->SetOverlayStyle(OT_BROWSE_BACK);
        }
    }
    return GM_OK;
}

// 0x802AA338
int gmfIThinkBrowserManager_EnableInput(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThinkBrowserManager* part = GetThisBrowser(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->m_isInputEnabled = true;
    return GM_OK;
}

gmFunctionEntry s_IThinkBrowserManagerLib[3] = {
    {"IThinkBrowserManager_PerformInit", gmfIThinkBrowserManager_PerformInit},
    {"IThinkBrowserManager_PerformOverlayShow", gmfIThinkBrowserManager_PerformOverlayShow},
    {"IThinkBrowserManager_EnableInput", gmfIThinkBrowserManager_EnableInput},
};

// 0x802AA3E0
void BindIThinkBrowserManagerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_IThinkBrowserManagerLib, ARRAY_SIZE(s_IThinkBrowserManagerLib));
}
