// Loot Scootin': The player's character: finding its arm bones and posing the arms to hold the stack
// of ingots. The file name is made up (the original's isn't known). The m_... strings are script
// property names (real); the other names are made up. Unknown things keep their address names.

#include "game/minigames/bonus/lootscootin/LSPlayer.h"
#include "game/minigames/bonus/lootscootin/IThink_LSPlayer.h"
#include "game/util/RenderMatrix.h"
#include "game/util/MotionUtil.h"
#include "game/util/ObjectUtil.h"
#include "game/minigames/bonus/tetheredandweathered/TWGroundPlayer.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/macros.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include <math.h>
#include <new>

extern "C" {
RwMatrixTag* RwMatrixTranslate(RwMatrixTag* a_matrix, const RwV3d* a_translation, int a_combine);
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* a_matrix, const void* a_tolerance);
}

#pragma explicit_zero_data on
int g_lsExtendedBonesDefault = 0;
#pragma explicit_zero_data off

// 0x802695B0
LSPlayer::LSPlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0) {
    m_leftHandBone = -1;
    m_rightHandBone = -1;
    m_areArmsPosed = false;
    m_bottomIngotAngle = 0.0f;
    m_leftArmAngle = 0.0f;
    m_rightArmAngle = 0.0f;
    m_ingotWidth = 0.0f;
}

// 0x80269640
LSPlayer::~LSPlayer() {
}

void LS_PoseArmsBeforeDraw(IRender* a_render);

// 0x802696C4
bool LSPlayer::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    m_think = CreateIThink_LSPlayer(this, reinterpret_cast<LSPlayerData*>(a_data));
    if (m_render != 0) {
        m_render->m_preDraw = LS_PoseArmsBeforeDraw;
    }
    return true;
}

// 0x80269728
IThink_LSPlayer* LSPlayer::GetThink() const {
    return static_cast<IThink_LSPlayer*>(m_think);
}

// 0x80269730
// Set as the render part's pre-draw callback
void LS_PoseArmsBeforeDraw(IRender* a_render) {
    if (a_render == 0 || a_render->IComponent::m_owner == 0 ||
        a_render->IComponent::m_owner->GetType() != GOT_LS_PLAYER) {
        return;
    }
    static_cast<LSPlayer*>(a_render->IComponent::m_owner)->PoseArms();
}

// The bone the script property a_name names (-1 if there isn't one)
static inline int FindBoneByProperty(LSPlayer* a_player, const String& a_name) {
    const char* none = "";
    return a_player->GetOrCreateHierarchy()->FindBoneId(a_player->m_script->GetString(a_name.m_chars, none));
}

static inline const IScript* GetConstScript(const LSPlayer* a_player) {
    return a_player->m_script;
}

// 0x8026978C
// An arm's bones are those the script lists one by one, or all from the data's arm bone to its end
void LSPlayer::OnPostLoaded() {
    GameObject::OnPostLoaded();
    IThink_LSPlayer* part = static_cast<IThink_LSPlayer*>(m_think);
    m_leftHandBone = GetOrCreateHierarchy()->FindBoneId(part->m_params.m_leftHandBone);
    m_rightHandBone = GetOrCreateHierarchy()->FindBoneId(part->m_params.m_rightHandBone);
    int i;
    if (m_script->GetInt("m_useExtendedBoneDefinitions", g_lsExtendedBonesDefault) != 0) {
        const IScript* script = GetConstScript(this);
        for (unsigned int side = 0; side < ARRAY_SIZEU(m_armBones); side++) {
            for (int i = 0;;) {
                String name;
                if (side == 0) {
                    name.Format("m_leftArmBone%d", i);
                } else {
                    name.Format("m_rightArmBone%d", i);
                }
                if (script->m_table.Get(g_scriptMachine, name.m_chars).m_type != GM_NULL) {
                    int bone = FindBoneByProperty(this, name);
                    if (bone >= 0) {
                        m_armBones[side].Add(bone);
                    }
                    i++;
                } else {
                    break;
                }
            }
        }
    } else {
        int left = GetOrCreateHierarchy()->FindBoneId(part->m_params.m_leftArmBone);
        int right = GetOrCreateHierarchy()->FindBoneId(part->m_params.m_rightArmBone);
        int leftEnd = FindBoneIdByFrameName(this, part->m_params.m_leftArmBone);
        int rightEnd = FindBoneIdByFrameName(this, part->m_params.m_rightArmBone);
        if (left >= 0 && leftEnd >= 0) {
            for (i = left; i <= leftEnd; i++) {
                m_armBones[0].Add(i);
            }
        }
        if (right >= 0 && rightEnd >= 0) {
            for (i = right; i <= rightEnd; i++) {
                m_armBones[1].Add(i);
            }
        }
    }
}

// 0x80269A3C
void LSPlayer::AddToUpdateLists() {
    GameObject::AddToUpdateLists();
    static_cast<IThink_LSPlayer*>(m_think)->ReadEventTimes();
}

// 0x80269A70
// With nothing carried the arms ease back to rest
void LSPlayer::PoseArms() {
    if (m_areArmsPosed) {
        return;
    }
    m_areArmsPosed = true;
    if (m_bottomIngotAngle == 0.0f) {
        MoveTowards(&m_leftArmAngle, 0.0f, 0.10471976f);
        MoveTowards(&m_rightArmAngle, 0.0f, 0.10471976f);
        if (m_leftArmAngle != 0.0f) {
            TurnArm(&m_armBones[0], m_leftArmAngle);
        }
        if (m_rightArmAngle != 0.0f) {
            TurnArm(&m_armBones[1], m_rightArmAngle);
        }
    } else {
        float offset = m_ingotWidth * tanf(m_bottomIngotAngle);
        SpreadArm(&m_armBones[0], -offset, &m_leftArmAngle);
        SpreadArm(&m_armBones[1], offset, &m_rightArmAngle);
    }
}

// 0x80269B60
void LSPlayer::SpreadArm(const Array<int>* a_arm, float a_offset, float* a_angle) {
    if (a_arm->m_size >= 2) {
        Vector3 start = m_animate->GetBonePosition(a_arm->m_data[0], true);
        unsigned int last = a_arm->m_size - 1;
        Vector3 end = m_animate->GetBonePosition(a_arm->m_data[last], true);
        // Its length seen from the side
        Vector3 along(0.0f, end.y - start.y, end.z - start.z);
        *a_angle = atanf(a_offset / sqrtf(along.x * along.x + along.y * along.y + along.z * along.z));
        TurnArmAbout(a_arm, start, *a_angle);
    }
}

// 0x80269D30
void LSPlayer::TurnArm(const Array<int>* a_arm, float a_angle) {
    if (a_arm->m_size >= 1) {
        TurnArmAbout(a_arm, m_animate->GetBonePosition(a_arm->m_data[0], true), a_angle);
    }
}

// 0x80269DA8
void LSPlayer::TurnArmAbout(const Array<int>* a_arm, const Vector3& a_pivot,
                            float a_angle) {
    RenderMatrix rotation;
    rotation.SetIdentity();
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    rotation.m_matrix.up.y = cosine;
    rotation.m_matrix.up.z = sine;
    rotation.m_matrix.at.z = cosine;
    rotation.m_matrix.at.y = -sine;
    for (unsigned int i = 0; i < a_arm->m_size; i++) {
        int bone = a_arm->m_data[i];
        if (bone >= 0) {
            RwMatrixTag* matrix =
                reinterpret_cast<RwMatrixTag*>(&fn_8032C22C(m_animate->AnimBlender::m_hierarchy)[bone]);
            Vector3 position(matrix->pos);
            Vector3 relative = position - a_pivot;
            RotateVector(&rotation.m_matrix, &relative);
            Vector3 shift = (a_pivot + relative) - position;
            RwMatrixTranslate(matrix, reinterpret_cast<RwV3d*>(&shift), 2);
            RwMatrixTransform(matrix, &rotation.m_matrix, 2);
            RwMatrixOptimize(matrix, 0);
        }
    }
}
