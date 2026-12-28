// Tethered & Weathered: The think part that blends an object's three animations (still, leaning one
// way, leaning the other) by how hard the manager's wind blows.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/bonus/tetheredandweathered/IThink_TW_WindAnim.h"
#include "game/minigames/bonus/tetheredandweathered/IThink_TW_Manager.h"
#include "game/objects/IThink_AnimControl.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/memory/EngineHeap.h"
#include "engine/world/World.h"
#include <new>

inline IThink_TW_WindAnim::IThink_TW_WindAnim() {
    m_lastWind = 0.0f;
}

// 0x80126838
IThink_TW_WindAnim::~IThink_TW_WindAnim() {
}

// 0x801268A0
IThink_TW_WindAnim* CreateIThink_TW_WindAnim(GameObject* a_object, ObjectData* a_data) {
    IThink_TW_WindAnim* part = new (MemAlloc(sizeof(IThink_TW_WindAnim), 0)) IThink_TW_WindAnim;
    part->SetOwner(a_object);
    LoadAnimControlData(part, a_data);
    return part;
}

// 0x80126938
void IThink_TW_WindAnim::Release() {
    this->~IThink_TW_WindAnim();
    MemFree(this);
}

// 0x8012697C
void IThink_TW_WindAnim::Update(float a_dt) {
    IRender* model = IComponent::m_owner->m_render;
    if (model != 0) {
        // Only for a model that blends animations by weight
        switch (model->GetType()) {
        case 2: {
            IThink_TW_Manager* manager = static_cast<IThink_TW_Manager*>(
                IComponent::m_owner->m_world->FindObject("MAN_manager")->m_think);
            float wind;
            if (manager->m_wind < 0.0f) {
                wind = -(manager->m_gustFade * manager->m_gustStrength - manager->m_wind);
            } else {
                wind = manager->m_gustFade * manager->m_gustStrength + manager->m_wind;
            }
            if (wind != m_lastWind) {
                m_animController.BeginUpdate(IComponent::m_owner->m_animate);
                float limit = 1.0f + manager->m_gustStrengthMax;
                if (wind > 0.0f) {
                    if (wind >= limit) {
                        m_anims[0].m_weight = -1.0f;
                    } else {
                        m_anims[0].m_weight = limit - wind;
                    }
                    m_anims[1].m_weight = wind;
                } else {
                    if (wind <= -limit) {
                        m_anims[0].m_weight = -1.0f;
                    } else {
                        m_anims[0].m_weight = limit + wind;
                    }
                    m_anims[2].m_weight = -wind;
                }
                m_animController.EndUpdate();
            }
            m_lastWind = wind;
            break;
        }
        }
    }
}
