// Tethered & Weathered: The kite's object (type 0x3B): set up from its data, and on start it finds
// the manager and its partner, puts the rope's handle on itself and ties Sandy's kite model on.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/bonus/tetheredandweathered/TWKitePlayer.h"
#include "game/objects/IThink_Line.h"
#include "game/system/SBLevel.h"
#include "game/minigames/bonus/tetheredandweathered/IThink_TW_KitePlayer.h"
#include "game/minigames/bonus/tetheredandweathered/TWGroundPlayer.h"
#include "engine/world/Zone.h"
#include "game/util/RenderMatrix.h"
#include "game/rendering/Viewport.h"
#include "engine/camera/Camera.h"
#include "game/system/GameObjectType.h"

// 0x800F5B18
TWKitePlayer::TWKitePlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x800F5BCC
TWKitePlayer::~TWKitePlayer() {
}

// 0x800F5C68
bool TWKitePlayer::Init(World* a_world, ObjectData* a_data) {
    TWKitePlayerData* data = static_cast<TWKitePlayerData*>(a_data);
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_TW_KitePlayer(this, a_data);
    m_managerName = data->m_managerName;
    m_ropeNumber = data->m_ropeNumber;
    m_ropeBoneName = data->m_ropeBoneName;
    m_tailBoneName = data->m_tailBoneName;
    m_usesSandyKite = data->m_usesSandyKite != 0;
    m_sandyKiteBoneName = data->m_sandyKiteBoneName;
    if (m_render != 0) {
        // (the render part calls it with itself)
        m_render->m_preDraw = TW_DrawKiteTail;
    }
    return true;
}

// 0x800F5D18
bool TWKitePlayer::Unload() {
    return GenericPlayer::Unload();
}

// 0x800F5D38
void TWKitePlayer::OnLoaded() {
    SBLevel* level = static_cast<SBLevel*>(m_world);
    m_manager = level->FindObject(m_managerName.CStr());
    for (int i = 0; i < level->m_playerObjects.m_size; i++) {
        GameObject* player = GetObjectCopy(level->m_playerObjects[i]);
        if (player != 0 && player->GetType() == GOT_TW_GROUND_PLAYER &&
            m_ropeNumber == static_cast<TWGroundPlayer*>(player)->m_ropeNumber) {
            m_runner = player;
            break;
        }
    }
    IHierarchy* hierarchy = GetOrCreateHierarchy();
    if (hierarchy != 0) {
        String name;
        name.Format("OBJ_Rope%d", m_ropeNumber);
        GameObject* rope = level->FindObject(name.CStr());
        if (rope != 0) {
            static_cast<IThink_Line*>(rope->m_think)->m_stepOnDraw = 1;
            GameObject* handle = level->CreateObject("TMP_RopeHandle", 0, m_zones[0]->m_data->m_name, false);
            static_cast<Line*>(rope)->m_endObject = handle;
            if (handle != 0) {
                RenderMatrix matrix;
                matrix.SetIdentity();
                matrix.m_matrix.flags &= ~MATRIX_IDENTITY;
                RwFrameTransform(handle->m_frame, &matrix.m_matrix, 0);
                IHierarchy* handleHierarchy = handle->GetOrCreateHierarchy();
                if (handleHierarchy != 0) {
                    hierarchy->AddChild(handleHierarchy, m_ropeBoneName.CStr());
                }
            }
        }
        if (m_usesSandyKite) {
            GameObject* sandy = level->FindObject("OBJ_SandyKite");
            if (sandy != 0) {
                RenderMatrix matrix;
                matrix = ToRenderMatrix(sandy->GetMatrix());
                matrix.m_matrix.pos.x = 0.0f;
                matrix.m_matrix.pos.y = 0.0f;
                matrix.m_matrix.pos.z = 0.0f;
                matrix.m_matrix.flags &= ~MATRIX_IDENTITY;
                RwFrameTransform(sandy->m_frame, &matrix.m_matrix, 0);
                IHierarchy* sandyHierarchy = sandy->GetOrCreateHierarchy();
                if (sandyHierarchy != 0) {
                    hierarchy->AddChild(sandyHierarchy, m_sandyKiteBoneName.CStr());
                    IThink_TW_KitePlayer* kite = static_cast<IThink_TW_KitePlayer*>(m_think);
                    kite->m_kiteModel = sandy;
                    kite->m_modelMatrix = matrix;
                }
            }
        }
    }
    Viewport* viewport = g_viewportManager->GetFirstViewport();
    Camera* camera = viewport != 0 ? viewport->GetCamera() : 0;
    camera->Track(this, 1.0f);
    GenericPlayer::OnLoaded();
}
