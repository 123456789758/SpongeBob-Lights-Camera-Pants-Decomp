// Mother of Pearl: The Clamu's object (type 0x7F), which makes the Clamu's think part (see
// IThink_MOP_Clamu.cpp).
// The file name is made up (the original's isn't known). The names are made up.

#include "game/minigames/bonus/motherofpearl/MOPClamu.h"
#include "game/minigames/bonus/motherofpearl/IThink_MOP_Clamu.h"
#include "engine/objects/ScriptedObject.h"
#include "engine/camera/FollowCameraMode.h"
#include "engine/world/Zone.h"
#include "game/system/GameObjectType.h"

// 0x8024E2E4
MOPClamu::MOPClamu(const GameObjectHandle& a_handle, int a_type)
    : AnimControlObject(a_handle, a_type) {
}

// 0x8024E328
MOPClamu::~MOPClamu() {
}

// 0x8024E390
bool MOPClamu::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_MOP_Clamu(this, static_cast<MOP_ClamuData*>(a_data));
    return true;
}

// 0x8024E3DC
bool MOPClamu::Unload() {
    return AnimControlObject::Unload();
}

// 0x8024E3FC
void MOPClamu::OnLoaded() {
    AnimControlObject::OnLoaded();
}

// 0x8024E41C
unsigned int MOPClamu::GetType() {
    return GOT_MOP_CLAMU;
}
