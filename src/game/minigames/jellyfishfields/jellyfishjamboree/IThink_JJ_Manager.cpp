// Jellyfish Jamboree: The jellyfish manager's think part: it keeps the list of whirlpools, starts
// dances between jellyfish, lets them know when players are near, runs the beat box and makes
// jellyfish for the scripts.
// The file name is made up (the original's isn't known). The script parts of the gmf names are real;
// the other names are made up.
#include "engine/macros.h"
#include "game/objects/IMoveFly.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Manager.h"
#include "game/system/CallScriptFunction.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJWhirlpool.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJJellyfish.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Jellyfish.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Player.h"
#include "game/system/SBLevel.h"
#include "game/util/RenderMatrix.h"
#include "game/rendering/Viewport.h"
#include "game/UnlockIds.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Whirlpool.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/physics/CollisionWorld.h"
#include "engine/physics/CollisionObject.h"
#include "engine/world/Zone.h"
#include "engine/math/Origin.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include <math.h>
#include <new>
#include "engine/input/Input.h"
#include "engine/physics/SphereTests.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "engine/math/VectorSet.h"

// The default constructor is inlined in this file (OrientedBoxTests.cpp has the copy that's linked)
inline Vector3::Vector3() {}

// The height the ways are checked at (the computer player uses it too)
extern const float g_jjPathHeight = 0.15f;

// 0x8018507C
IThink_JJ_Manager::~IThink_JJ_Manager() {
    // Goes through the whirlpools, but does nothing with them
    for (IThink_JJ_WhirlpoolNode* node = m_whirlpools.m_first; node != 0; node = node->m_next) {
    }
}

// Inlined in CreateIThink_JJ_Manager
inline IThink_JJ_Manager::IThink_JJ_Manager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0), m_hasBeatPhase(false) {
    m_scriptedState = false;
    m_danceCheckTimer = 0.0f;
    m_isBeatBoxOn = false;
    m_beatBoxPosition = g_origin;
    unk48 = -1;
}

// 0x8018514C
IThink_JJ_Manager* CreateIThink_JJ_Manager(GameObject* a_object, ObjectData* a_data) {
    IThink_JJ_Manager* part = new (MemAlloc(sizeof(IThink_JJ_Manager), 0)) IThink_JJ_Manager;
    part->SetOwner(a_object);
    BindJJManagerLib(g_scriptMachine);
    return part;
}

// 0x8018522C
void IThink_JJ_Manager::Release() {
    this->~IThink_JJ_Manager();
    MemFree(this);
}

// 0x80185270
void IThink_JJ_Manager::AddOrRemoveWhirlpool(const GameObjectHandle& a_whirlpool, bool a_add) {
    if (a_add) {
        IThink_JJ_WhirlpoolNode* node =
            new (MemAlloc(sizeof(IThink_JJ_WhirlpoolNode), 0)) IThink_JJ_WhirlpoolNode;
        node->m_whirlpool = a_whirlpool;
        m_whirlpools.Add(node);
    } else {
        for (IThink_JJ_WhirlpoolNode* node = m_whirlpools.m_first; node != 0; StepNode(node)) {
            if (node->m_whirlpool == a_whirlpool) {
                m_whirlpools.Remove(node);
                break;
            }
        }
    }
}

// 0x8018539C
void IThink_JJ_Manager::Update(float a_dt) {
    SBLevel* world = static_cast<SBLevel*>(IComponent::m_owner->m_world);
    if (world != 0) {
        m_hasBeatPhase = false;
        bool isBeatBoxOff = true;
        if (m_isBeatBoxOn) {
            StepBeatBox(a_dt);
            isBeatBoxOff = false;
        }
        JJ_CallScriptWithTime(IComponent::m_owner, "OnUpdate", a_dt);
        m_danceCheckTimer += a_dt;
        if (m_danceCheckTimer > 0.5f) {
            m_danceCheckTimer = 0.0f;
            if (isBeatBoxOff) {
                UpdateJellyfishEncounters();
            }
        }
        if (m_isBeatBoxOn) {
            JJ_CallScriptWithTime(IComponent::m_owner, "OnBeatBoxUpdate", a_dt);
        }
        m_zappingJellyfish.Resize(0);
        for (unsigned int i = 0; i < world->m_jellyfish.m_size; i++) {
            GameObject* jellyfish = JJ_LookUp(JJ_GetHandle(world->m_jellyfish, i));
            if (jellyfish != 0 && JJ_GetJellyfishThink(jellyfish)->m_aiState == AIS_ZAPPING) {
                m_zappingJellyfish.Add(jellyfish->m_handle);
            }
        }
    }
}

// 0x80185558
void IThink_JJ_Manager::StepBeatBox(float a_dt) {
}

// How far a_object is from (a_x, a_z) seen from above, squared
static inline float FlatDistanceSq(float a_x, float a_z, GameObject* a_object) {
    float dx = a_x - a_object->m_frame->modelling.pos.x;
    float dz = a_z - a_object->m_frame->modelling.pos.z;
    return dx * dx + dz * dz;
}

// 0x8018555C
void IThink_JJ_Manager::UpdateJellyfishEncounters() {
    SBLevel* world = static_cast<SBLevel*>(IComponent::m_owner->m_world);
    if (world == 0) {
        return;
    }
    for (unsigned int i = 0; i < world->m_jellyfish.m_size; i++) {
        GameObject* jellyfish = JJ_LookUp(JJ_GetHandle(world->m_jellyfish, i));
        if (jellyfish != 0) {
            float x = jellyfish->m_frame->modelling.pos.x;
            float z = jellyfish->m_frame->modelling.pos.z;
            for (int j = 0; j < world->m_playerObjects.m_size; j++) {
                if (world->GetPlayerObjects()[j].m_value == 0) {
                    continue;
                }
                GameObject* player = JJ_LookUp(world->GetPlayerObjects()[j]);
                if (player != 0) {
                    JJ_GetJellyfishThink(jellyfish)->CallOnPlayerNear(FlatDistanceSq(x, z, player), player);
                }
            }
            if (JJ_GetJellyfishThink(jellyfish)->CanDance()) {
                for (unsigned int k = i + 1; k < world->m_jellyfish.m_size; k++) {
                    GameObject* other = JJ_LookUp(JJ_GetHandle(world->m_jellyfish, k));
                    if (other != 0 && JJ_GetJellyfishThink(other)->CanDance()) {
                        if (FlatDistanceSq(x, z, other) <= JJ_GetJellyfishThink(jellyfish)->GetDancingRadiusSq()) {
                            JJ_GetJellyfishThink(jellyfish)->StartDancing(other);
                            JJ_GetJellyfishThink(other)->StartDancing(jellyfish);
                            break;
                        }
                    }
                }
            }
        }
    }
}

// 0x801857F4
bool IThink_JJ_Manager::Activate() {
    return true;
}

// 0x801857FC
void IThink_JJ_Manager::Deactivate() {
}

// 0x80185800
void IThink_JJ_Manager::SetBeatBox(bool a_isOn, GameObject* a_player) {
    if (!a_isOn || !m_isBeatBoxOn) {
        m_isBeatBoxOn = a_isOn;
        m_beatBoxPosition = PositionOf(a_player);
        JJ_CallScriptWithSwitch(IComponent::m_owner, "OnBeatBoxActive", a_isOn);
        if (!a_isOn) {
            Viewport* viewport = g_viewportManager->m_sky;
            RwRGBAReal colour;
            colour.red = 0.0f;
            colour.green = 0.0f;
            colour.blue = 0.0f;
            colour.alpha = 0.0f;
            FadeViewportTo(viewport, 0.0f, &colour, 0);
        }
    }
}

// 0x801858A0
bool IThink_JJ_Manager::IsBeatBoxOn(Vector3* a_position) {
    if (m_isBeatBoxOn) {
        if (a_position != 0) {
            *a_position = m_beatBoxPosition;
        }
        return true;
    }
    return false;
}

// 0x801858DC
bool IThink_JJ_Manager::IsBlocked(const Vector3* a_position, IThink_JJ_Player* a_player) {
    for (IThink_JJ_WhirlpoolNode* node = m_whirlpools.m_first; node != 0; StepNode(node)) {
        GameObject* whirlpool = JJ_LookUp(node->m_whirlpool);
        if (whirlpool != 0 && JJ_GetWhirlpoolThink(whirlpool) != 0) {
            float reach = a_player != 0 ? 0.3f + JJ_GetWhirlpoolThink(whirlpool)->GetPlayerRadius(a_player)
                                   : JJ_GetWhirlpoolThink(whirlpool)->GetRadius();
            if (Distance(*a_position, PositionOf(whirlpool)) <= reach) {
                return true;
            }
        }
    }
    return GetFloorHeight(IComponent::m_owner, a_position->x, a_position->z, 0.0f) > g_jjPathHeight;
}

// Sets a_out to a_vector
static inline void CopyVector(Vector3& a_out, Vector3 a_vector) {
    a_out.z = a_vector.z;
    a_out.y = a_vector.y;
    a_out.x = a_vector.x;
}

// 0x80185B14
Vector3 IThink_JJ_Manager::ClipPath(float a_radius, IThink_JJ_Player* a_player, Vector3 a_from,
                                    Vector3 a_to, bool a_checkWhirlpools, bool* a_isHit) {
    a_from.y = g_jjPathHeight;
    a_to.y = g_jjPathHeight;
    if (a_isHit != 0) {
        *a_isHit = false;
    }
    Vector3 end;
    CopyVector(end, a_to);
    Vector3 direction = end - a_from;
    Normalize(direction);
    if (a_checkWhirlpools) {
        for (IThink_JJ_WhirlpoolNode* node = m_whirlpools.m_first; node != 0; StepNode(node)) {
            GameObject* whirlpool = JJ_LookUp(node->m_whirlpool);
            if (whirlpool != 0 && JJ_GetWhirlpoolThink(whirlpool) != 0) {
                float reach = 0.3f + JJ_GetWhirlpoolThink(whirlpool)->GetPlayerRadius(a_player);
                Vector3 center = PositionOf(whirlpool);
                if (sqrtf((a_from - center).LengthSquared()) <= reach) {
                    if (a_isHit != 0) {
                        *a_isHit = true;
                    }
                    return a_from;
                }
                float distance = 0.0f;
                if (RayHitsSphere(reach, reinterpret_cast<const Vector3Inline*>(&center),
                                  reinterpret_cast<const Vector3Inline*>(&a_from),
                                  reinterpret_cast<const Vector3Inline*>(&direction), &distance) &&
                    distance > 0.0f) {
                    if (distance < sqrtf((a_to - a_from).LengthSquared())) {
                        if (a_isHit != 0) {
                            *a_isHit = true;
                        }
                        Vector3 point;
                        SetSum(point, a_from, direction * distance);
                        if (Distance(point, a_from) < Distance(end, a_from)) {
                            end = point;
                        }
                    }
                }
            }
        }
    }
    CollisionWorld* collision = g_world->m_collisionWorld;
    if (collision->TouchesSphere(a_radius, &a_from, GROUP_LEVEL_ONLY,
                                 (unsigned int)IComponent::m_owner->m_zones[0])) {
        if (a_isHit != 0) {
            *a_isHit = true;
        }
        return a_from;
    }
    CollisionHit castHit;
    if (collision->CastSphere(a_radius, &a_from, &a_to, &castHit, GROUP_LEVEL_ONLY,
                              (unsigned int)IComponent::m_owner->m_zones[0])) {
        if (a_isHit != 0) {
            *a_isHit = true;
        }
        if (Distance(castHit.m_point, a_from) < Distance(end, a_from)) {
            end = castHit.m_point;
        }
    }
    return end;
}

// Makes a jellyfish of a_size at a_position (NULL if it can't)
inline GameObject* IThink_JJ_Manager::CreateJellyfish(const Vector3& a_position, int a_size) {
    if (IComponent::m_owner->m_zones[0] != 0) {
        const char* room = IComponent::m_owner->m_zones[0]->m_data->m_name;
        const char* defaultName = "TMP_jellyfish";
        const char* name = IComponent::m_owner->m_script
                               ->GetString("m_jellyfishTemplateName", defaultName);
        if (a_size >= 0 && a_size < JJ_JELLYFISH_SIZE_COUNT && room != 0 && name != 0) {
            GameObject* jellyfish = IComponent::m_owner->m_world->CreateObject(name, 0, room, true);
            if (jellyfish != 0) {
                JJ_SetJellyfishSize(jellyfish, a_size);
                if (IComponent::m_owner->m_world != 0 && IComponent::m_owner->m_zones[0] != 0) {
                    RenderMatrix matrix = GetRenderMatrix(jellyfish);
                    matrix.m_matrix.pos.x = a_position.x;
                    matrix.m_matrix.pos.y = a_position.y;
                    matrix.m_matrix.pos.z = a_position.z;
                    IComponent::m_owner->m_world->MoveObject(jellyfish, IComponent::m_owner->m_zones[0],
                                                             &matrix.m_matrix);
                }
                return jellyfish;
            }
        }
    }
    return 0;
}

// The think part of the thread's object (NULL if it isn't the manager)
static inline IThink_JJ_Manager* GetThisManager(gmThread* a_thread) {
    GameObject* object = static_cast<GameObject*>(a_thread->ThisUser_NoChecks());
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_JJ_MANAGER) {
        return 0;
    }
    return static_cast<IThink_JJ_Manager*>(object->m_think);
}

// 0x801865B8
// JJ_CreateJellyfish(position, target, size): makes a jellyfish and sends it to the target. size is
// 0 (small), 1 (medium) or 2 (large)
int gmfJJ_CreateJellyfish(gmThread* a_thread) {
    IThink_JJ_Manager* part = GetThisManager(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(3);
    GM_CHECK_USER_PARAM(const Vector3*, GM_VECTOR3, position, 0);
    GM_CHECK_USER_PARAM(const Vector3*, GM_VECTOR3, target, 1);
    GM_CHECK_INT_PARAM(size, 2);
    GameObject* jellyfish = part->CreateJellyfish(*position, size);
    //! @bug: jellyfish isn't checked for NULL until after its mover is read, so a size other than 0 to 2
    //! crashes. Nothing in the game passes one
#if FIX_BUGS
    if (jellyfish == 0) {
        return GM_EXCEPTION;
    }
#endif
    IMoveFly* mover = static_cast<IMoveFly*>(jellyfish->m_move);
    if (mover != 0) {
        mover->SetFlags(MOVE_STATE_TO_TARGET);
        mover->SetScriptFlags(MOVE_OPT_UNSCALED);
        mover->SetTarget(target);
    }
    if (jellyfish != 0 && jellyfish->m_script != 0 && jellyfish->m_script->GetUserObject() != 0) {
        a_thread->PushUser(jellyfish->m_script->GetUserObject());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801868E8
// JJ_GetJellyfishCount()
int gmfJJ_GetJellyfishCount(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_JJ_Manager* part = GetThisManager(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    SBLevel* world =
        static_cast<SBLevel*>(part->IComponent::m_owner->m_world);
    if (world == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(world->m_jellyfish.m_size);
    return GM_OK;
}

// 0x801869E0
// JJ_GetJellyfish(index): the script object of the index'th jellyfish; no script calls it
int gmfJJ_GetJellyfish(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(index, 0);
    IThink_JJ_Manager* part = GetThisManager(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    SBLevel* world =
        static_cast<SBLevel*>(part->IComponent::m_owner->m_world);
    if (world == 0) {
        return GM_EXCEPTION;
    }
    GameObject* jellyfish = 0;
    if (index >= 0 && index < (int)world->m_jellyfish.m_size) {
        GameObjectHandle handle = JJ_GetHandle(world->m_jellyfish, index);
        jellyfish = GetObject(handle);
    }
    if (jellyfish != 0) {
        a_thread->PushUser(jellyfish->m_script->GetUserObject());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80186B7C
// JJ_Manager_SetScriptedState(on): whether a script holds the jellyfish still
int gmfJJ_Manager_SetScriptedState(gmThread* a_thread) {
    IThink_JJ_Manager* part = GetThisManager(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    part->m_scriptedState = on != 0;
    return GM_OK;
}

gmFunctionEntry s_JJ_ManagerLib[] = {
    {"JJ_CreateJellyfish", gmfJJ_CreateJellyfish},
    {"JJ_GetJellyfishCount", gmfJJ_GetJellyfishCount},
    {"JJ_GetJellyfish", gmfJJ_GetJellyfish},
    {"JJ_Manager_SetScriptedState", gmfJJ_Manager_SetScriptedState},
};

// 0x80186C60
void BindJJManagerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_JJ_ManagerLib, ARRAY_SIZE(s_JJ_ManagerLib));
}
