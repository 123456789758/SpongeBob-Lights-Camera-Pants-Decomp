// Goo-ladiators: the rider's object (type 0x48): makes the IThink_GL_Player think part, remembers
// where it started and adds itself to the manager's riders.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/boatingschool/gooladiators/GLPlayer.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Manager.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Player.h"
#include "game/effects/FxP2P.h"
#include "engine/math/Origin.h"
#include "engine/objects/GameObject.h"
#include "engine/world/World.h"
#include "engine/world/Zone.h"

inline Vector3::Vector3() {}

// 0x8014DBDC
GLPlayer::GLPlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
    m_startPosition = g_origin;
    m_startFacing = g_origin;
    m_dropHeight = 1.7f;
    m_hookBoneName = 0;
    m_launcherBoneName = 0;
}

// 0x8014DC70
GLPlayer::~GLPlayer() {
}

// 0x8014DCD8
bool GLPlayer::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    GLPlayerData* data = reinterpret_cast<GLPlayerData*>(a_data);
    m_hookBoneName = data->m_hookBoneName;
    m_launcherBoneName = data->m_launcherBoneName;
    m_dropHeight = data->m_dropHeight;
    m_think = CreateIThink_GL_Player(this, data);
    return true;
}

// 0x8014DD3C
bool GLPlayer::Unload() {
    return GenericPlayer::Unload();
}

// 0x8014DD5C
void GLPlayer::OnLoaded() {
    GenericPlayer::OnLoaded();
    IThink_GL_Player* rider = GL_GetRiderPart(this);
    if (rider != 0) {
        IThink_GL_Manager* manager = GL_GetRiderPart(this)->GetManager();
        if (manager != 0) {
            manager->AddRider(this);
        }
    }
}

// 0x8014DDB4
void GLPlayer::OnPostLoaded() {
    GameObject::OnPostLoaded();
    GL_GetRiderPart(this)->ReadScriptProperties();
}

// 0x8014DDEC
void GLPlayer::AddToUpdateLists() {
    RememberStart();
    GameObject::AddToUpdateLists();
}

// 0x8014DE20
void GLPlayer::RememberStart() {
    m_startPosition = PositionOf(this);
    m_startFacing = FacingOf(this);
}

// 0x8014DE5C
IThink_GL_Player* GL_GetRiderPart(GameObject* a_object) {
    return static_cast<IThink_GL_Player*>(a_object->m_think);
}

// 0x8014DE64
bool GL_IsTargetable(const GameObject* a_object) {
    IThink_GL_Player* rider = static_cast<IThink_GL_Player*>(a_object->m_think);
    if (rider == 0) {
        return false;
    }
    if (rider->m_state != GL_RIDER_RIDING || rider->IsInvincible() || rider->IsOutsideArena()) {
        return false;
    }
    return true;
}
