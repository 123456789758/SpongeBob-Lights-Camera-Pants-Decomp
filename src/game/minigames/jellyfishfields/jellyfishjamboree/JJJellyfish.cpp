// Jellyfish Jamboree: The jellyfish object. It makes this minigame's think part for itself, and
// its model is scaled by its size (or squashed).
// The file name is made up (the original's isn't known). The names are made up, except the names of
// the values read from the script (real (script)).
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJJellyfish.h"
#include "game/menus/FrontEndScreen.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Jellyfish.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Player.h"
#include "engine/physics/Transform.h"
#include "engine/world/World.h"
#include "engine/math/MatrixUtil.h"
#include "game/system/GameObjectType.h"

extern "C" {
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* a_matrix, const void* a_tolerance);
}

// The default model scale of each size
float g_jjJellyfishScaleSmall = 1.0f;
float g_jjJellyfishScaleMedium = 1.5f;
float g_jjJellyfishScaleLarge = 2.0f;

// The vector's default constructor, which leaves it unset
inline Vector3::Vector3() {}

// 0x8017B4CC
JJJellyfish::JJJellyfish(const GameObjectHandle& a_handle) : Jellyfish(a_handle) {
    m_size = 0;
    m_scale = 1.0f;
}

// 0x8017B520
JJJellyfish::~JJJellyfish() {
}

// 0x8017B588
// Makes this minigame's think part, not the one Jellyfish makes
bool JJJellyfish::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_animSetName = String(static_cast<JellyfishData*>(a_data)->m_animSetName);
    m_think = CreateIThink_JJ_Jellyfish(this, static_cast<JellyfishData*>(a_data));
    return true;
}

// 0x8017B5F8
bool JJJellyfish::Unload() {
    return Jellyfish::Unload();
}

// 0x8017B618
void JJJellyfish::OnLoaded() {
    Jellyfish::OnLoaded();
}

// 0x8017B638
void JJJellyfish::OnPostLoaded() {
    GameObject::OnPostLoaded();
    JJ_SetJellyfishSize(this, m_size);
    JJ_GetJellyfishThink(this)->fn_vt44();
}

// 0x8017B688
void JJ_SetJellyfishSize(GameObject* a_jellyfish, int a_size) {
    JJJellyfish* jellyfish = static_cast<JJJellyfish*>(a_jellyfish);
    jellyfish->m_size = a_size;
    if (jellyfish->m_isLoaded) {
        switch (jellyfish->m_size) {
        case JJ_JELLYFISH_SMALL:
            jellyfish->SetModelScale(
                GetScriptFloat(jellyfish, "m_jellyfishScaleSmall", g_jjJellyfishScaleSmall));
            break;
        case JJ_JELLYFISH_MEDIUM:
            jellyfish->SetModelScale(
                GetScriptFloat(jellyfish, "m_jellyfishScaleMedium", g_jjJellyfishScaleMedium));
            break;
        case JJ_JELLYFISH_LARGE:
            jellyfish->SetModelScale(
                GetScriptFloat(jellyfish, "m_jellyfishScaleLarge", g_jjJellyfishScaleLarge));
            break;
        }
    }
}

// 0x8017B74C
void JJJellyfish::SetModelScale(float a_scale) {
    m_scale = a_scale;
    Matrix matrix = m_frame->modelling;
    TransformRemoveScale(reinterpret_cast<Transform*>(&matrix), 0);
    matrix.right.x *= a_scale;
    matrix.right.y *= a_scale;
    matrix.right.z *= a_scale;
    matrix.up.x *= a_scale;
    matrix.up.y *= a_scale;
    matrix.up.z *= a_scale;
    matrix.at.x *= a_scale;
    matrix.at.y *= a_scale;
    matrix.at.z *= a_scale;
    RwMatrixOptimize(&matrix, 0);
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(m_frame, &matrix, 0);
    ReadScale();
}

// 0x8017B8C8
void JJ_SquashJellyfish(GameObject* a_jellyfish, const Vector3* a_scale) {
    Matrix matrix = a_jellyfish->m_frame->modelling;
    TransformRemoveScale(reinterpret_cast<Transform*>(&matrix), 0);
    matrix.right.x *= a_scale->x;
    matrix.right.y *= a_scale->x;
    matrix.right.z *= a_scale->x;
    matrix.up.x *= a_scale->y;
    matrix.up.y *= a_scale->y;
    matrix.up.z *= a_scale->y;
    matrix.at.x *= a_scale->z;
    matrix.at.y *= a_scale->z;
    matrix.at.z *= a_scale->z;
    RwMatrixOptimize(&matrix, 0);
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(a_jellyfish->m_frame, &matrix, 0);
}

// 0x8017BA3C
IThink_JJ_Jellyfish* JJ_GetJellyfishThink(GameObject* a_object) {
    return static_cast<IThink_JJ_Jellyfish*>(a_object->m_think);
}

// 0x8017BA44
unsigned int JJJellyfish::GetType() {
    return GOT_JJ_JELLYFISH;
}
