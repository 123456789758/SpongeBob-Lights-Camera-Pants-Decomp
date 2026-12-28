// The Tide Piper: The jellyfish's think part and its scripts' functions. No script uses the four
// thrust setters.
// The file name is made up (the original's isn't known). The script parts of the gmf names are
// real; the other names are made up.
#include "game/minigames/jellyfishfields/thetidepiper/IThink_Jellyfish.h"
#include "game/rendering/MaterialManager.h"
#include "game/minigames/jellyfishfields/thetidepiper/Jellyfish.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/math/MatrixUtil.h"
#include "engine/objects/parts/ICollide.h"
#include "game/objects/IMoveFly.h"
#include "engine/objects/parts/IMoveJitter.h"
#include "engine/memory/EngineHeap.h"
#include "game/system/SBLevel.h"
#include "game/system/GameObjectType.h"
#include "engine/macros.h"
#include "gmThread.h"
#include "engine/scripts/ScriptThis.h"
#include <stdlib.h>

// Stand-in for the players' think part: only its vt60 is called. IThinkPlayer's is empty and the
// Tide Piper's players don't override it
class IThink_JellyfishMode : public IThink {
public:
    virtual void fn_vt3C() = 0;
    virtual void fn_vt40() = 0;
    virtual void fn_vt44() = 0;
    virtual void fn_vt48() = 0;
    virtual void fn_vt4C() = 0;
    virtual void fn_vt50() = 0;
    virtual void fn_vt54() = 0;
    virtual void fn_vt58() = 0;
    virtual void fn_vt5C() = 0;
    virtual void fn_vt60(GameObject* a_jellyfish) = 0;
};

extern "C" {
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* matrix, const void* tolerance);
}

// 0x800DB18C
IThink_Jellyfish::IThink_Jellyfish() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
    unk28 = 0;
    m_thrustAnimLength = 0.0f;
    m_thrustAnimName = "";
    m_thrustStart = 0.0f;
    m_thrustStop = 0.5f;
    m_thrustAccel = 3.0f;
    m_thrustDecel = -1.5f;
    m_squashWidth = 0.0f;
    m_squashLength = 0.0f;
    m_squashPhase = 0.0f;
    m_state = 0;
}

// 0x800DB224
IThink_Jellyfish::~IThink_Jellyfish() {
    if (IComponent::m_owner != 0 && IComponent::m_owner->m_world != 0) {
        static_cast<SBLevel*>(IComponent::m_owner->m_world)->RemoveJellyfish(
            IComponent::m_owner);
    }
}

// 0x800DB2AC
IThink_Jellyfish* CreateIThink_Jellyfish(GameObject* a_object, JellyfishData* a_data) {
    IThink_Jellyfish* part = new (MemAlloc(sizeof(IThink_Jellyfish), 0)) IThink_Jellyfish;
    part->SetOwner(a_object);
    part->SetData(a_data);
    BindJellyfishLib(g_scriptMachine);
    return part;
}

// 0x800DB398
void IThink_Jellyfish::SetData(JellyfishData* a_data) {
    m_thrustAnimName = a_data->m_thrustAnimName;
    m_thrustStart = a_data->m_thrustStart;
    m_thrustStop = a_data->m_thrustStop;
    m_thrustAccel = a_data->m_thrustAccel;
    m_thrustDecel = a_data->m_thrustDecel;
    m_squashWidth = a_data->m_squashWidth;
    m_squashLength = a_data->m_squashLength;
    m_squashPhase = a_data->m_squashPhase;
    static_cast<SBLevel*>(IComponent::m_owner->m_world)->AddJellyfish(
        IComponent::m_owner);
}

// 0x800DB400
void IThink_Jellyfish::Release() {
    this->~IThink_Jellyfish();
    MemFree(this);
}

// 0x800DB444
void IThink_Jellyfish::SetThrustAnimSpeed(float a_speed) {
    if (IComponent::m_owner != 0 && IComponent::m_owner->m_render != 0 &&
        IComponent::m_owner->m_render->GetClump() != 0) {
        SetUVAnimSpeed(a_speed, IComponent::m_owner->m_render->GetClump(), m_thrustAnimName);
    }
}

// 0x800DB4CC
float IThink_Jellyfish::GetThrustAnimLength() {
    if (m_thrustAnimLength == 0.0f && IComponent::m_owner != 0 && IComponent::m_owner->m_render != 0 &&
        IComponent::m_owner->m_render->GetClump() != 0) {
        m_thrustAnimLength = GetUVAnimDuration(IComponent::m_owner->m_render->GetClump(), m_thrustAnimName);
    }
    return m_thrustAnimLength;
}

// 0x800DB55C
float IThink_Jellyfish::GetThrustAnimTime() {
    if (IComponent::m_owner != 0 && IComponent::m_owner->m_render != 0 &&
        IComponent::m_owner->m_render->GetClump() != 0) {
        return GetUVAnimTime(IComponent::m_owner->m_render->GetClump(), m_thrustAnimName);
    }
    return -1.0f;
}

// 0x800DB5DC
// Sets the acceleration, squashes the object and tells the players it touches
void IThink_Jellyfish::Update(float a_dt) {
    GameObject* object = IComponent::m_owner;
    IMoveFly* mover = static_cast<IMoveFly*>(object->m_move);
    float time = -1.0f;
    float phase = -1.0f;
    if (object->m_render != 0 && object->m_render->GetClump() != 0) {
        time = GetThrustAnimTime();
        float animLength = GetThrustAnimLength();
        if (time >= 0.0f && animLength > 0.0f) {
            phase = time / animLength;
            time = phase;
        }
    }
    if ((m_thrustStart < m_thrustStop && m_thrustStart < time && m_thrustStop > time) ||
        (m_thrustStart >= m_thrustStop && (m_thrustStart < time || m_thrustStop > time))) {
        mover->SetAcceleration(m_thrustAccel);
    } else {
        mover->SetAcceleration(m_thrustDecel);
    }
    if (phase >= 0.0f) {
        // From 1 to the full squash at m_squashPhase and back
        Jellyfish* jellyfish = static_cast<Jellyfish*>(IComponent::m_owner);
        Matrix matrix = jellyfish->m_frame->modelling;
        float scaleX = jellyfish->m_scaleX;
        float scaleY = jellyfish->m_scaleY;
        float scaleZ = jellyfish->m_scaleZ;
        float width;
        float length;
        if (phase < m_squashPhase) {
            float blend = phase / m_squashPhase;
            length = blend * (m_squashLength - 1.0f) + 1.0f;
            width = blend * (m_squashWidth - 1.0f) + 1.0f;
        } else {
            float blend = (phase - m_squashPhase) / (1.0f - m_squashPhase);
            length = blend * (1.0f - m_squashLength) + m_squashLength;
            width = blend * (1.0f - m_squashWidth) + m_squashWidth;
        }
        scaleX *= width;
        scaleY *= width;
        scaleZ *= length;
        TransformRemoveScale((Transform*)&matrix, 0);
        matrix.right.x *= scaleX;
        matrix.right.y *= scaleX;
        matrix.right.z *= scaleX;
        matrix.up.x *= scaleY;
        matrix.up.y *= scaleY;
        matrix.up.z *= scaleY;
        matrix.at.x *= scaleZ;
        matrix.at.y *= scaleZ;
        matrix.at.z *= scaleZ;
        RwMatrixOptimize(&matrix, 0);
        GameObject* owner = IComponent::m_owner;
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(owner->m_frame, &matrix, 0);
    }
    if (TellsPlayersItTouches()) {
        ICollide* collision = object->m_collide;
        if (collision != 0) {
            SBLevel* world = static_cast<SBLevel*>(object->m_world);
            int count = world->m_playerObjects.m_size;
            for (int i = 0; i < count; i++) {
                GameObjectHandle handle = world->m_playerObjects[i];
                GameObject* other = GetObject(handle);
                if (other != 0 && IsTouching(collision, other->m_collide) && other->m_think != 0) {
                    static_cast<IThink_JellyfishMode*>(other->m_think)->fn_vt60(object);
                }
            }
        }
    }
}

// 0x800DBA50
bool IThink_Jellyfish::Activate() {
    ICollide* collision = IComponent::m_owner->m_collide;
    if (collision != 0) {
        collision->m_offset = Vector3(0.0f, 0.0f, 0.0f);
    }
    return true;
}

static inline IThink_Jellyfish* GetThisJellyfish(gmThread* a_thread) {
    GameObject* object = GetThisObject(a_thread);
    if (object != 0 && object->GetType() == GOT_JELLYFISH) {
        return static_cast<IThink_Jellyfish*>(object->m_think);
    }
    return 0;
}

// 0x800DBA78
// JellyfishGetState()
int gmfJellyfishGetState(gmThread* a_thread) {
    IThink_Jellyfish* part = GetThisJellyfish(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(part->m_state);
    return GM_OK;
}

// 0x800DBB3C
// JellyfishSetState(state)
int gmfJellyfishSetState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(value, 0);
    IThink_Jellyfish* part = GetThisJellyfish(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->m_state = value;
    return GM_OK;
}

// 0x800DBC00
// JellyfishSetThrustAnimStart(fraction)
int gmfJellyfishSetThrustAnimStart(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(value, 0);
    IThink_Jellyfish* part = GetThisJellyfish(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->m_thrustStart = value;
    return GM_OK;
}

// 0x800DBD04
// JellyfishSetThrustAnimStop(fraction)
int gmfJellyfishSetThrustAnimStop(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(value, 0);
    IThink_Jellyfish* part = GetThisJellyfish(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->m_thrustStop = value;
    return GM_OK;
}

// 0x800DBE08
// JellyfishSetThrustAccel(acceleration)
int gmfJellyfishSetThrustAccel(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(value, 0);
    IThink_Jellyfish* part = GetThisJellyfish(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->m_thrustAccel = value;
    return GM_OK;
}

// 0x800DBF0C
// JellyfishSetThrustDecel(acceleration)
int gmfJellyfishSetThrustDecel(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(value, 0);
    IThink_Jellyfish* part = GetThisJellyfish(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->m_thrustDecel = value;
    return GM_OK;
}

gmFunctionEntry s_jellyfishLib[] = {
    {"JellyfishGetState", gmfJellyfishGetState},
    {"JellyfishSetState", gmfJellyfishSetState},
    {"JellyfishSetThrustAnimStart", gmfJellyfishSetThrustAnimStart},
    {"JellyfishSetThrustAnimStop", gmfJellyfishSetThrustAnimStop},
    {"JellyfishSetThrustAccel", gmfJellyfishSetThrustAccel},
    {"JellyfishSetThrustDecel", gmfJellyfishSetThrustDecel},
};

// 0x800DC010
void BindJellyfishLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_jellyfishLib, ARRAY_SIZE(s_jellyfishLib));
}
