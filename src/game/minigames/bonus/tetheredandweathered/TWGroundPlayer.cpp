// Tethered & Weathered: The runner's object (type 0x3A): set up from its data, and on
// start it finds the manager and its partner's kite, shows its rope and puts a handle on it. Its
// movement is in IThink_TW_GroundPlayer.cpp.
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.
#include "game/minigames/bonus/tetheredandweathered/TWGroundPlayer.h"
#include "game/minigames/bonus/tetheredandweathered/IThink_TW_GroundPlayer.h"
#include "game/objects/IThink_Line.h"
#include "game/system/SBLevel.h"
#include "game/minigames/bonus/tetheredandweathered/TWKitePlayer.h"
#include "game/util/RenderMatrix.h"
#include "engine/objects/parts/Module.h"
#include "engine/camera/Camera.h"
#include "engine/objects/parts/IRenderPart.h"
#include "game/rendering/Viewport.h"
#include "engine/world/Zone.h"
#include "game/system/GameObjectType.h"
#include <math.h>
#include <new>

extern "C" {
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrixTag* a_matrix, int combine);
}

// 0x800FCFA0
bool MoveTowards(float* a_value, float a_target, float a_step) {
    float delta = Clamp(a_target - *a_value, -a_step, a_step);
    if (fabsf(delta) < a_step) {
        *a_value = a_target;
        return true;
    }
    *a_value += delta;
    return false;
}

static GameObject* GetRope(const TWGroundPlayer* a_runner);

// 0x800FCFFC
TWGroundPlayer::TWGroundPlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
}

// 0x800FD098
// Hides the rope again
TWGroundPlayer::~TWGroundPlayer() {
    GameObject* rope = GetRope(this);
    if (rope != 0) {
        rope->m_render->Enable(false);
    }
}

// 0x800FD148
bool TWGroundPlayer::Init(World* a_world, ObjectData* a_data) {
    TWGroundPlayerData* data = static_cast<TWGroundPlayerData*>(a_data);
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_TW_GroundPlayer(this, data);
    m_managerName = data->m_managerName;
    m_ropeNumber = data->m_ropeNumber;
    m_ropeBoneName = data->m_ropeBoneName;
    m_carryBoneName = data->m_carryBoneName;
    return true;
}

// 0x800FD1C0
bool TWGroundPlayer::Unload() {
    return GenericPlayer::Unload();
}

// 0x800FD1E0
void TWGroundPlayer::OnLoaded() {
    SBLevel* level = static_cast<SBLevel*>(m_world);
    m_manager = level->FindObject(m_managerName.CStr());
    for (int i = 0; i < level->m_playerObjects.m_size; i++) {
        GameObject* player = GetObjectCopy(level->m_playerObjects[i]);
        if (player != 0 && player->GetType() == GOT_TW_KITE_PLAYER &&
            m_ropeNumber == static_cast<TWKitePlayer*>(player)->m_ropeNumber) {
            m_kite = player;
            break;
        }
    }
    GameObject* rope = GetRope(this);
    IHierarchy* hierarchy = GetOrCreateHierarchy();
    if (rope != 0 && hierarchy != 0) {
        rope->m_render->Enable(true);
        IThink_Line* ropePart = static_cast<IThink_Line*>(rope->m_think);
        ropePart->SetLimit(1, 1, 0, 0.1f);
        ropePart->m_stepOnDraw = 1;
        GameObject* handle = level->CreateObject("TMP_RopeHandle", 0, m_zones[0]->m_data->m_name, false);
        static_cast<Line*>(rope)->m_startObject = handle;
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
    Viewport* viewport = g_viewportManager->GetFirstViewport();
    Camera* camera = viewport != 0 ? viewport->GetCamera() : 0;
    camera->Track(this, 1.0f);
    GenericPlayer::OnLoaded();
}

// 0x800FD44C
static GameObject* GetRope(const TWGroundPlayer* a_runner) {
    String name;
    name.Format("OBJ_Rope%d", a_runner->m_ropeNumber);
    GameObject* rope = g_world->FindObject(name.CStr());
    return rope;
}
