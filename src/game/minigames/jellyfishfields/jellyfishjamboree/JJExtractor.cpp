// Jellyfish Jamboree: An extractor's object. It loads its animations and finds its bones, and it
// turns the arm's bones before it's drawn.
// The file name is made up (the original's isn't known). The names are made up, except the names of
// the values read from the script (real (script)).
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJExtractor.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Jellyfish.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/objects/parts/Module.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/physics/Transform.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include <math.h>
#include "engine/math/Vector3Normalize.h"
#include "game/system/GameObjectType.h"

extern "C" {
RwMatrixTag* RwMatrixTranslate(RwMatrixTag* a_matrix, const RwV3d* a_translation, int a_combine);
RwMatrixTag* RwMatrixRotate(RwMatrixTag* a_matrix, const RwV3d* a_axis, float a_angle, int a_combine);
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* a_matrix, const void* a_tolerance);
}

// The vector's default constructor, which leaves it unset
inline Vector3::Vector3() {}

// The string of that name in the object's script (a_default if there's none)
static inline const char* GetScriptString(GameObject* a_object, const char* a_name, const char* a_default) {
    const char* value = a_default;
    value = a_object->m_script->GetString(a_name, value);
    return value;
}

// 0x8018C3A0
JJExtractor::JJExtractor(const GameObjectHandle& a_handle)
    : ScriptedObject(a_handle, 0) {
    m_leftHandBone = -1;
    m_rightHandBone = -1;
    m_jamLevelAttach = -1;
    m_armBaseBone = -1;
    m_armLastBone = -1;
    m_animSetName = 0;
    m_jamJarjellyHeightMax = 1.0f;
    m_gaugeNeedleMinDeg = 0.0f;
    m_gaugeNeedleMaxDeg = 360.0f;
    m_homeDirection = Vector3(0.0f, 0.0f, 1.0f);
    m_jarOffset = Vector3(0.0f, 0.0f, 1.0f);
    m_armAngle = 90.0f;
    m_isArmSwivelled = false;
}

// 0x8018C444
JJExtractor::~JJExtractor() {
}

// 0x8018C4AC
bool JJExtractor::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_JJ_Extractor(this, a_data);
    m_animSetName = static_cast<JJExtractorData*>(a_data)->m_animSetName;
    if (m_render != 0) {
        m_render->m_preDraw = JJ_PreDrawExtractor;
    }
    return true;
}

// 0x8018C518
bool JJExtractor::Unload() {
    return GameObject::Unload();
}

// 0x8018C538
void JJExtractor::OnLoaded() {
    GameObject::OnLoaded();
    if (m_animate != 0 && m_animate->m_controller != 0) {
        m_animate->m_controller->LoadSet(m_animSetName);
    }
}

// 0x8018C584
void JJExtractor::OnPostLoaded() {
    GameObject::OnPostLoaded();
    JJ_GetExtractorThink(this)->ReadProperties();

    m_leftHandBone = GetOrCreateHierarchy()->FindBoneId(GetScriptString(this, "m_leftHandBone", "wrist_L"));
    m_rightHandBone = GetOrCreateHierarchy()->FindBoneId(GetScriptString(this, "m_rightHandBone", "wrist_R"));
    m_jamLevelAttach = GetOrCreateHierarchy()->FindBoneId(GetScriptString(this, "m_jamLevelAttach", "jam_level"));
    const char* swivel = GetScriptString(this, "m_armSwivelBase", "arm_swivel");
    m_armBaseBone = GetOrCreateHierarchy()->FindBoneId(swivel);
    m_armLastBone = FindBoneIdByFrameName(this, swivel);
    m_jamJarjellyHeightMax = GetScriptFloat(this, "m_jamJarjellyHeightMax", 0.4f);
    m_gaugeNeedleMinDeg = GetScriptFloat(this, "m_gaugeNeedleMinDeg", 60.0f);
    m_gaugeNeedleMaxDeg = GetScriptFloat(this, "m_gaugeNeedleMaxDeg", -245.0f);
    m_homeDirection = m_frame->modelling.at;
    Normalize(m_homeDirection);
    if (m_jamLevelAttach >= 0 && m_animate != 0) {
        m_jarOffset = m_animate->GetBonePosition(m_jamLevelAttach, true);
    }
}

// 0x8018C87C
IThink_JJ_Extractor* JJ_GetExtractorThink(GameObject* a_object) {
    return static_cast<IThink_JJ_Extractor*>(a_object->m_think);
}

// 0x8018C884
void JJ_PreDrawExtractor(IRender* a_render) {
    if (a_render->IComponent::m_owner != 0) {
        static_cast<JJExtractor*>(a_render->IComponent::m_owner)->SwivelArm();
    }
}

// 0x8018C8B0
void JJExtractor::SwivelArm() {
    if (!m_isArmSwivelled) {
        m_isArmSwivelled = true;
        if (m_animate != 0) {
            RpHAnimHierarchy* hierarchy = HierarchyOf(m_animate);
            if (hierarchy != 0 && m_armBaseBone >= 0 && m_armLastBone >= 0) {
                Vector3 pivot(0.0f, 0.0f, 0.0f);
                for (int i = m_armBaseBone; i <= m_armLastBone; i++) {
                    RwMatrixTag* matrix = &reinterpret_cast<RwMatrixTag*>(fn_8032C22C(hierarchy))[i];
                    if (i == m_armBaseBone) {
                        pivot = matrix->pos;
                    }
                    const Vector3& toOrigin = -pivot;
                    RwMatrixTranslate(matrix, (RwV3d*)&toOrigin, 2);
                    RwV3d up = {0.0f, 1.0f, 0.0f};
                    float angle = 90.0f - m_armAngle;
                    RwMatrixRotate(matrix, &up, angle, 1);
                    RwMatrixRotate(matrix, &up, angle, 2);
                    RwMatrixTranslate(matrix, reinterpret_cast<RwV3d*>(&pivot), 2);
                    RwMatrixOptimize(matrix, 0);
                }
            }
        }
    }
}

// 0x8018CA40
unsigned int JJExtractor::GetType()
{
    return GOT_JJ_EXTRACTOR;
}
