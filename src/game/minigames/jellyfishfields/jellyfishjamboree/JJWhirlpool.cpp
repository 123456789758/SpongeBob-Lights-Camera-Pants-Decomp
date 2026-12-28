// Jellyfish Jamboree: The whirlpool object (type 0x56): it gives itself the whirlpool's think part
// (IThink_JJ_Whirlpool.cpp), and takes it off the manager's list when it's unloaded.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJWhirlpool.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Manager.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Whirlpool.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJManager.h"
#include "engine/camera/Camera.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/world/World.h"
#include "engine/math/MatrixUtil.h"

// 0x801935E8
JJWhirlpool::JJWhirlpool(const GameObjectHandle& a_handle)
    : ScriptedObject(a_handle, TYPE_FLAG_EFFECT_OBJECT), m_startScale(1.0f, 1.0f, 1.0f)
{
}

// 0x80193654
JJWhirlpool::~JJWhirlpool()
{
}

// 0x801936D8
bool JJWhirlpool::Init(World* a_world, ObjectData* a_data)
{
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_JJ_Whirlpool(this, a_data);
    return true;
}

// 0x80193724
IThink_JJ_Whirlpool* JJWhirlpool::GetThink() const
{
    return static_cast<IThink_JJ_Whirlpool*>(m_think);
}

// 0x8019372C
bool JJWhirlpool::Unload()
{
    IThink_JJ_Whirlpool* part = static_cast<IThink_JJ_Whirlpool*>(m_think);
    if (part != 0 && part->GetManagerObject() != 0) {
        IThink_JJ_Manager* manager =
            JJ_GetManagerThink(static_cast<IThink_JJ_Whirlpool*>(m_think)->GetManagerObject());
        if (manager != 0) {
            GameObjectHandle handle = GetHandle();
            JJ_GetManagerThink(static_cast<IThink_JJ_Whirlpool*>(m_think)->GetManagerObject())
                ->AddOrRemoveWhirlpool(handle, false);
        }
    }
    return GameObject::Unload();
}

// 0x801937A8
void JJWhirlpool::OnLoaded()
{
    GameObject::OnLoaded();
    MatrixGetScale(&m_frame->modelling, &m_startScale);
}

// 0x801937E4
void JJWhirlpool::OnPostLoaded()
{
    GameObject::OnPostLoaded();
    static_cast<IThink_JJ_Whirlpool*>(m_think)->OnPostLoaded();
}
