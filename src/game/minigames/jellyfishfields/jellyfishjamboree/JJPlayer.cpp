// Jellyfish Jamboree: The player's object. It finds its net's bones, moves the end of the net's pole
// out when the pole is extended (sweeping the net so it stops before what it would hit), and lets
// other units work the pole. The pole can only reach further with the telescopic pole, a power-up
// nothing in the game gives.
// The file name is made up (the original's isn't known). The names are made up, except the names of
// the values read from the script (real (script)).
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJPlayer.h"
#include "game/menus/FrontEndScreen.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Jellyfish.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Player.h"
#include "game/minigames/bonus/tetheredandweathered/TWGroundPlayer.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/physics/CollisionObject.h"
#include "engine/animation/AnimClip.h"
#include "engine/physics/ZoneCollisionWorld.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/World.h"
#include "game/system/GameObjectType.h"
#include <math.h>

extern "C" {
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* a_matrix, const void* a_tolerance);
RwMatrixTag* RwMatrixTranslate(RwMatrixTag* a_matrix, const RwV3d* a_translation, int a_combine);
#if FIX_BUGS
RwV3d* RwV3dTransformVector(RwV3d* a_out, const RwV3d* a_in, const RwMatrixTag* a_matrix);
#endif
}

void JJ_PreDrawPlayer(IRender* a_render);

// The vector's default constructor, which leaves it unset
inline Vector3::Vector3() {}

#pragma explicit_zero_data on
// The defaults: the extension when it's let go and at most, the net's radius, how fast the pole
// extends, and the largest share of the player's speed lost while it moves
float g_jjRetractedPoleLength = 0.0f;
#pragma explicit_zero_data off
float g_jjMaxPoleLength = 2.0f;
float g_jjNetRadius = 0.2f;
float g_jjPoleExtensionRate = 15.0f;
float g_jjMaxPoleSlowdown = 1.0f;

// 0x8017BBC0
JJPlayer::JJPlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
    m_isPoleOut = false;
    m_hasBoneOffset = false;
    m_isLagging = false;
    m_netPoleBone = -1;
    m_netStretchBone = -1;
    m_netCentreBone = -1;
    m_hasMovedBones = false;
    m_reachedTarget = false;
    m_poleLength = 0.0f;
}

// 0x8017BC38
JJPlayer::~JJPlayer() {
}

// 0x8017BCA0
bool JJPlayer::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_JJ_Player(this, reinterpret_cast<IThinkPlayerData*>(a_data));
    if (m_render != 0) {
        m_render->m_preDraw = JJ_PreDrawPlayer;
    }
    return true;
}

// 0x8017BD04
bool JJPlayer::Unload() {
    return GenericPlayer::Unload();
}

// 0x8017BD24
void JJPlayer::OnLoaded() {
    GenericPlayer::OnLoaded();
}

// 0x8017BD44
void JJPlayer::OnPostLoaded() {
    GameObject::OnPostLoaded();
    const char* defaultName = "net_pole_head";
    m_netPoleBone = GetOrCreateHierarchy()->FindBoneId(m_script->GetString("m_netPoleBone", defaultName));
    defaultName = "net_stretch";
    m_netStretchBone = GetOrCreateHierarchy()->FindBoneId(m_script->GetString("m_netStretchBone", defaultName));
    defaultName = "bob_connect";
    m_netCentreBone = GetOrCreateHierarchy()->FindBoneId(m_script->GetString("m_netCentreBone", defaultName));
    if (m_netPoleBone >= 0) {
        Vector3 headPosition = m_animate->GetBonePosition(m_netPoleBone, true);
        m_poleLength =
            sqrtf(headPosition.y * headPosition.y + headPosition.x * headPosition.x + headPosition.z * headPosition.z);
    }
    JJ_GetPlayerThink(this)->ReadProperties();
}

// 0x8017BF20
void JJPlayer::AddToUpdateLists() {
    GameObject::AddToUpdateLists();
    JJ_GetPlayerThink(this)->FindFreezeEvent();
}

// 0x8017BF58
void JJ_PreDrawPlayer(IRender* a_render) {
    if (a_render == 0 || a_render->IComponent::m_owner == 0
        || a_render->IComponent::m_owner->GetType() != GOT_JJ_PLAYER) {
        return;
    }
    static_cast<JJPlayer*>(a_render->IComponent::m_owner)->MovePoleBones();
}

// 0x8017BFB4
IThink_JJ_Player* JJ_GetPlayerThink(GameObject* a_object) {
    return static_cast<IThink_JJ_Player*>(a_object->m_think);
}

// 0x8017BFBC
void JJ_StopPole(GameObject* a_player) {
    JJPlayer* player = static_cast<JJPlayer*>(a_player);
    if (player->m_isPoleOut && player->m_poleTarget > 0.0f) {
        player->m_poleTarget = player->GetBoneOffset();
        player->m_isPoleOut = true;
    }
}

// The object as a player
static inline JJPlayer* AsJJPlayer(GameObject* a_object) {
    return static_cast<JJPlayer*>(a_object);
}

// Sends the pole to an extension
static inline void SetPoleTarget(JJPlayer* a_player, float a_length) {
    a_player->m_reachedTarget = false;
    a_player->m_laggingLength = JJ_GetPoleLength(a_player);
    a_player->m_isLagging = true;
    a_player->m_poleTarget = a_length;
    a_player->m_isPoleOut = true;
}

// The vector made one long (zero if it's zero)
static inline Vector3 UnitVector(Vector3 vector) {
    Vector3 result;
    result.x = vector.x;
    result.y = vector.y;
    result.z = vector.z;
    float length = sqrtf(result.LengthSquared());
    if (length == 0.0f) {
        result.x = result.y = result.z = 0.0f;
    } else {
        result *= 1.0f / length;
    }
    return result;
}

// 0x8017C010
// Only if the pole points near forwards and a little up
void JJ_ReachPole(GameObject* a_player, float a_distance) {
    float length = a_distance - AsJJPlayer(a_player)->m_poleLength;
    if (length <= 0.0f) {
        return;
    }
    if (AsJJPlayer(a_player)->m_netPoleBone < 0) {
        return;
    }
    Vector3 direction =
        UnitVector(AsJJPlayer(a_player)->m_animate->GetBonePosition(AsJJPlayer(a_player)->m_netPoleBone, true));
    Vector3 aim(0.0f, 0.2f, 0.8f);
    Normalize(aim);
    //! @bug: tests aim.y, which is always positive, not the pole's y, so a level or downward pole
    //! near enough to aim isn't turned away (nothing uses the telescopic pole)
#if FIX_BUGS
    if (Dot(direction, aim) <= 0.7f || direction.y <= 0.0f)
#else
    if (Dot(direction, aim) <= 0.7f || aim.y <= 0.0f)
#endif
    {
        AsJJPlayer(a_player)->m_isPoleOut = false;
        return;
    }
    if (AsJJPlayer(a_player)->m_isPoleOut && AsJJPlayer(a_player)->m_poleTarget < length) {
        return;
    }
    SetPoleTarget(AsJJPlayer(a_player), length);
}

// 0x8017C288
void JJ_RetractPole(GameObject* a_player) {
    JJPlayer* player = static_cast<JJPlayer*>(a_player);
    player->m_reachedTarget = false;
    player->m_laggingLength = JJ_GetPoleLength(player);
    player->m_isLagging = true;
    player->m_poleTarget = g_jjRetractedPoleLength;
    player->m_isPoleOut = true;
}

// 0x8017C2D4
float JJ_GetPoleLength(GameObject* a_player) {
    JJPlayer* player = static_cast<JJPlayer*>(a_player);
    return player->m_isPoleOut ? player->m_poleTarget : 0.0f;
}

// 0x8017C2F0
void JJ_DropPole(GameObject* a_player) {
    static_cast<JJPlayer*>(a_player)->m_isPoleOut = false;
}

// 0x8017C2FC
float JJ_GetMaxPoleLength(const GameObject* a_player) {
    return GetScriptFloat(a_player, "m_maxTelescopicPoleLength", g_jjMaxPoleLength);
}

// Not in the game (inlined into its callers, so the linker stripped it). Its string comes before
// JJ_ExtendPole's in the pool.
float JJPlayer::GetNetRadius() const {
    return GetScriptFloat(this, "m_netRadiusActual", g_jjNetRadius);
}

// 0x8017C330
void JJ_ExtendPole(GameObject* a_player, float a_deltaTime, float* a_speed) {
    if (AsJJPlayer(a_player)->m_isPoleOut) {
        float step = a_deltaTime * GetScriptFloat(AsJJPlayer(a_player), "m_telescopicPoleExtensionRate",
                                                  g_jjPoleExtensionRate);
        if (AsJJPlayer(a_player)->m_poleTarget > 0.0f) {
            AsJJPlayer(a_player)->SweepNet(step);
            if (AsJJPlayer(a_player)->m_poleTarget >= JJ_GetMaxPoleLength(AsJJPlayer(a_player))) {
                AsJJPlayer(a_player)->m_poleTarget = JJ_GetMaxPoleLength(AsJJPlayer(a_player));
                AsJJPlayer(a_player)->m_isPoleOut = true;
            }
        }
        float remaining = AsJJPlayer(a_player)->m_poleTarget - AsJJPlayer(a_player)->GetBoneOffset();
        if (remaining != 0.0f) {
            float share = Lesser(g_jjMaxPoleSlowdown, fabsf(remaining / step));
            float speedFactor = 1.0f - fabsf(share);
            float length = AsJJPlayer(a_player)->GetBoneOffset();
            if (MoveTowards(&length, AsJJPlayer(a_player)->m_poleTarget, step)) {
                AsJJPlayer(a_player)->m_isLagging = false;
            } else {
                AsJJPlayer(a_player)->m_laggingLength = length;
                AsJJPlayer(a_player)->m_isLagging = true;
            }
            *a_speed *= speedFactor;
        } else {
            AsJJPlayer(a_player)->m_isLagging = false;
        }
    }
}

// 0x8017C4BC
void JJPlayer::SweepNet(float a_step) {
    float length = GetBoneOffset();
    if (m_animate->AnimBlender::m_hierarchy != 0 && m_netPoleBone >= 0) {
        float moveY;
        float playerX = m_frame->modelling.pos.x;
        float playerY = m_frame->modelling.pos.y;
        float playerZ = m_frame->modelling.pos.z;
        RwMatrixTag* matrix =
            reinterpret_cast<RwMatrixTag*>(&fn_8032C22C(m_animate->AnimBlender::m_hierarchy)[m_netPoleBone]);
        //! @bug: the pole's direction is the model's, not turned with the player, so the net is swept
        //! the wrong way unless the player faces +z (nothing uses the telescopic pole)
        RwV3d poleAxis = matrix->at;
#if FIX_BUGS
        // Turned with the player
        RwV3dTransformVector(&poleAxis, &matrix->at, RwFrameGetLTM(m_frame));
#endif
        const Vector3 netPosition = m_animate->GetBonePosition(m_netPoleBone, false);
        float netX;
        float netZ;
        moveY = poleAxis.y * a_step;
        float moveX = poleAxis.x * a_step;
        float moveZ = poleAxis.z * a_step;
        float fraction = 0.0f;
        netX = netPosition.x;
        netZ = netPosition.z;
        float height = 2.0f * GetNetRadius() + playerY;
        if (length == 0.0f) {
            moveX += netX - playerX;
            moveZ += netZ - playerZ;
            netX = playerX;
            netZ = playerZ;
        }
        CollisionObject* collision = 0;
        if (m_collide != 0) {
            collision = m_collide->m_object;
        }
        unsigned int blockMask = 0;
        if (collision != 0) {
            blockMask = collision->m_blockMask;
            collision->m_blockMask = 0;
        }
        if (CastNet(&Vector3(netX, height, netZ), &Vector3(moveX, moveY, moveZ), &fraction)) {
            m_poleTarget = fraction * a_step + length;
            m_isPoleOut = true;
        }
        if (collision != 0) {
            collision->m_blockMask = blockMask;
        }
    }
}

// 0x8017C6F0
bool JJPlayer::CastNet(const Vector3* a_start, const Vector3* a_move, float* a_fraction) {
    ZoneCollisionWorld* collisionWorld = m_world->m_collisionWorld;
    if (collisionWorld == 0) {
        return false;
    }
    IScript* playerScript = m_script;
    // It writes to a_move although it's passed as const
    const_cast<Vector3*>(a_move)->y = 0.0f;
    if (collisionWorld->TouchesSphere(playerScript->GetFloat("m_netRadiusActual", g_jjNetRadius), a_start,
                                      GROUP_LEVEL | GROUP_OBJECT | GROUP_PLAYER, 0)) {
        *a_fraction = 0.0f;
        return true;
    }
    unsigned int ignored = (unsigned int)m_zones[0];
    float radius = GetNetRadius();
    Vector3 end(a_start->x + a_move->x, a_start->y + a_move->y, a_start->z + a_move->z);
    CollisionHit hit;
    if (collisionWorld->CastSphere(radius, a_start, &end, &hit, GROUP_LEVEL | GROUP_OBJECT | GROUP_PLAYER, ignored)) {
        *a_fraction = hit.m_fraction;
        return true;
    }
    return false;
}

// 0x8017C80C
void JJPlayer::MovePoleBones() {
    if (m_hasMovedBones) {
        return;
    }
    m_hasMovedBones = true;
    m_hasBoneOffset = false;
    if (m_isPoleOut && m_animate != 0 && m_netPoleBone >= 0) {
        RpHAnimHierarchy* hierarchy = HierarchyOf(m_animate);
        if (hierarchy != 0) {
            RwMatrixTag* matrix = reinterpret_cast<RwMatrixTag*>(&fn_8032C22C(hierarchy)[m_netPoleBone]);
            RwV3d offset = matrix->at;
            float length = m_poleTarget;
            if (m_isLagging) {
                length = m_laggingLength;
            } else {
                m_reachedTarget = true;
            }
            offset.x *= length;
            offset.y *= length;
            offset.z *= length;
            m_boneOffset = length;
            m_hasBoneOffset = true;
            RwMatrixTranslate(matrix, &offset, 2);
            RwMatrixOptimize(matrix, 0);
            if (m_netStretchBone >= 0) {
                matrix = reinterpret_cast<RwMatrixTag*>(&fn_8032C22C(hierarchy)[m_netStretchBone]);
                RwMatrixTranslate(matrix, &offset, 2);
                RwMatrixOptimize(matrix, 0);
            }
            if (m_netCentreBone >= 0) {
                matrix = reinterpret_cast<RwMatrixTag*>(&fn_8032C22C(hierarchy)[m_netCentreBone]);
                RwMatrixTranslate(matrix, &offset, 2);
                RwMatrixOptimize(matrix, 0);
            }
        }
    }
}

// 0x8017C9A0
float JJPlayer::GetBoneOffset() {
    return m_hasBoneOffset ? m_boneOffset : 0.0f;
}
