// Inflatable Pants: The player's character object (type 0x61, its think part is IThink_IP_Player.cpp):
// it swells its pants as they fill, shows a particle effect while air is let out, and notes how far
// it moved.
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.

#include "game/minigames/goolagoon/inflatablepants/IPPlayer.h"
#include "game/players/PlayerObject.h"
#include "game/minigames/goolagoon/inflatablepants/IP_InflateMorph.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/objects/parts/IRenderPart.h"
#include "game/util/MotionUtil.h"
#include "game/util/ObjectUtil.h"
#include "game/minigames/goolagoon/inflatablepants/IThink_IP_Manager.h"
#include "game/minigames/goolagoon/inflatablepants/IThink_IP_Player.h"
#include "engine/animation/AnimClip.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/World.h"
#include "engine/math/MatrixUtil.h"
#include "game/system/GameObjectType.h"

extern "C" {
RwMatrixTag* RwMatrixTranslate(RwMatrixTag* matrix, const RwV3d* translation, int combine);
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* matrix, const void* tolerance);
}

void IP_SlideBonesPreDraw(IRender* a_part);

// 0x80007C74 (the out-of-line copy)
inline Vector3::Vector3() {
}

// 0x801B8A2C
IPPlayer::IPPlayer(const GameObjectHandle& a_handle) : GenericPlayer(a_handle, 0), m_hasLastPos(false) {
    m_leftFirstBone = -1;
    m_leftLastBone = -1;
    m_rightFirstBone = -1;
    m_rightLastBone = -1;
    m_fill = 0.0f;
    m_areBonesSlid = false;
    m_gravity.x = 0.0f;
    m_gravity.y = 0.0f;
    m_gravity.z = 0.0f;
    m_releaseEffect.m_value = 0;
    m_releaseEffectTime = 0.0f;
    m_isReleaseEffectWanted = false;
    m_lastDt = 0.0f;
    m_startPos.x = 0.0f;
    m_startPos.y = 0.0f;
    m_startPos.z = 0.0f;
    m_movement.x = 0.0f;
    m_movement.y = 0.0f;
    m_movement.z = 0.0f;
    memset(&m_settings, 0, sizeof(m_settings));
    unk85 = false;
    m_bounds.m_center.x = m_bounds.m_center.y = m_bounds.m_center.z = 0.0f;
    m_bounds.m_radius = 0.0f;
    m_hasBounds = false;
}

// 0x801B8B10
IPPlayer::~IPPlayer() {
}

// 0x801B8B90
bool IPPlayer::Init(World* a_world, ObjectData* a_data) {
    PlayerObject::Init(a_world, a_data);
    m_settings = static_cast<IPPlayerData*>(a_data)->m_settings;
    m_think = CreateIThink_IP_Player(this, static_cast<IP_PlayerThinkData*>(a_data));
    if (m_render != 0) {
        m_render->m_preDraw = IP_SlideBonesPreDraw;
    }
    return true;
}

// 0x801B8C3C
bool IPPlayer::Unload() {
    return GenericPlayer::Unload();
}

// 0x801B8C5C
void IPPlayer::OnLoaded() {
    GenericPlayer::OnLoaded();
}

// 0x801B8C7C
bool IPPlayer::Load() {
    if (m_move != 0) {
        m_gravity = *static_cast<IMoveBiPed*>(m_move)->GetGravityVector();
    }
    return GameObject::Load();
}

// 0x801B8CE0
void IPPlayer::TakeBounds() {
    if (!m_hasBounds && m_animate != 0 && m_animate->m_controller != 0 && IsSetReady(m_animate->m_controller) &&
        m_render != 0) {
        m_hasBounds = true;
        m_render->GetBoundingSphere(&m_bounds);
    }
}

// 0x801B8D74
float IPPlayer::GetRadius() const {
    if (m_hasBounds && GetThink()->m_isPlayerOnGround && !GetThink()->IsJumping()) {
        return 0.9f * m_bounds.m_radius;
    }
    return m_fill * (m_settings.m_fullRadius - m_settings.m_emptyRadius) + m_settings.m_emptyRadius;
}

// 0x801B8DF0
Vector3 IPPlayer::GetCenter() const {
    Vector3 center = m_collide->m_object->m_center;
    center.y += 0.5f * m_settings.m_boneSlideY * m_fill;
    return center;
}

// 0x801B8E28
void IPPlayer::OnPostLoaded() {
    GameObject::OnPostLoaded();
    const char* left = m_settings.m_leftBoneName;
    m_leftFirstBone = GetOrCreateHierarchy()->FindBoneId(left);
    m_leftLastBone = FindBoneIdByFrameName(this, left);
    const char* right = m_settings.m_rightBoneName;
    m_rightFirstBone = GetOrCreateHierarchy()->FindBoneId(right);
    m_rightLastBone = FindBoneIdByFrameName(this, right);
    if (strlen(left) == 0 && strlen(right) == 0) {
    }
    // The effect, hung on this object a little above its origin
    GameObject* effect = m_world->CreateObject(m_settings.m_releaseEffectName, 0, m_name.m_chars, true);
    if (effect != 0) {
        RwMatrixTag matrix = effect->GetMatrix();
        matrix.pos.x = 0.0f;
        matrix.pos.y = 0.1f;
        matrix.pos.z = 0.0f;
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(effect->m_frame, &matrix, 0);
        m_releaseEffect = effect->m_handle;
    }
}

// 0x801B8FB0
void IPPlayer::AddToUpdateLists() {
    GameObject::AddToUpdateLists();
    m_startPos = m_frame->modelling.pos;
}

// 0x801B8FF8
// Called before it's drawn
void IP_SlideBonesPreDraw(IRender* a_part) {
    if (a_part == 0 || a_part->IComponent::m_owner == 0 ||
        a_part->IComponent::m_owner->GetType() != GOT_IP_PLAYER) {
        return;
    }
    static_cast<IPPlayer*>(a_part->IComponent::m_owner)->SlideBones();
}

// 0x801B9054
IThink_IP_Player* IPPlayer::GetThink() const {
    return static_cast<IThink_IP_Player*>(m_think);
}

// 0x801B905C
void IPPlayer::SetFill(float a_fill) {
    m_fill = a_fill;
    m_areBonesSlid = false;
}

// 0x801B906C
// Once a step
void IPPlayer::SlideBones() {
    if (!m_areBonesSlid) {
        Vector3 pos(m_frame->modelling.pos);
        if (m_hasLastPos) {
            m_movement = pos - m_lastPos;
        }
        m_lastPos = pos;
        m_hasLastPos = true;
        m_areBonesSlid = true;
        float fill = m_fill;
        m_morph.Update(fill, this, GetThink()->m_morphAnim);
        Vector3 slide(m_settings.m_boneSlideX * fill, m_settings.m_boneSlideY * fill,
                      m_settings.m_boneSlideZ * fill);
        if (fill > 0.0f && m_animate != 0) {
            RpHAnimHierarchy* hierarchy = HierarchyOf(m_animate);
            if (hierarchy != 0) {
                // Slide one side's bones by it, then the other side's the mirrored way
                int first = m_leftFirstBone;
                int last = m_leftLastBone;
                if (first >= 0 && last > first) {
                    for (int i = first; i <= last; i++) {
                        RwMatrixTag* bone = reinterpret_cast<RwMatrixTag*>(fn_8032C22C(hierarchy)) + i;
                        RwMatrixTranslate(bone, reinterpret_cast<const RwV3d*>(&slide), 2);
                        RwMatrixOptimize(bone, 0);
                    }
                }
                first = m_rightFirstBone;
                last = m_rightLastBone;
                if (first >= 0 && last > first) {
                    Vector3 mirrored(-slide.x, slide.y, slide.z);
                    for (int i = first; i <= last; i++) {
                        RwMatrixTag* bone = reinterpret_cast<RwMatrixTag*>(fn_8032C22C(hierarchy)) + i;
                        RwMatrixTranslate(bone, reinterpret_cast<const RwV3d*>(&mirrored), 2);
                        RwMatrixOptimize(bone, 0);
                    }
                }
            }
        }
    }
}

// 0x801B9240
void IPPlayer::StepReleaseEffect(float a_dt) {
    m_lastDt = a_dt;
    UpdateReleaseEffect(a_dt);
}

// 0x801B9264
Vector3 IPPlayer::GetMovement() const {
    return m_movement;
}

// 0x801B9280
void IPPlayer::StopReleaseEffect() {
    m_isReleaseEffectWanted = false;
    m_releaseEffectTime = 0.0f;
    UpdateReleaseEffect(1.0f);
}

// 0x801B92B4
void IPPlayer::UpdateReleaseEffect(float a_dt) {
    if (m_isReleaseEffectWanted) {
        if (m_releaseEffectTime < m_settings.m_releaseEffectRunOn) {
            m_releaseEffectTime += a_dt;
        }
        m_isReleaseEffectWanted = false;
    } else {
        if (m_releaseEffectTime > 0.0f) {
            m_releaseEffectTime -= a_dt;
        }
    }
    bool on = m_releaseEffectTime > 0.0f;
    GameObject* effect = GetObject(m_releaseEffect);
    if (effect != 0) {
        if (effect->m_render != 0 && effect->m_render->GetType() == 4) {
            static_cast<IPfx*>(effect->m_render)->SetEmitting(on);
        }
        // Nothing is done with this test, but it's needed to match
        if (on) {
            return;
        }
    }
}

// A matrix on the stack: its flags are cleared when it's made
struct IPPlayerMatrix : public RwMatrixTag {
    IPPlayerMatrix() { flags = 0; }
    IPPlayerMatrix& operator=(const RwMatrixTag& a_matrix) {
        *reinterpret_cast<MatrixData*>(this) = reinterpret_cast<const MatrixData&>(a_matrix);
        return *this;
    }
};

// 0x801B93A8
void IPPlayer::PointReleaseEffect(const Vector3* a_direction, Vector3 a_up) {
    GameObject* effect = GetObject(m_releaseEffect);
    if (effect != 0) {
        if (effect->m_render != 0) {
            effect->m_render->m_enabled = 1;
        }
        m_isReleaseEffectWanted = true;
        // The effect is turned at right angles to the direction and a_up, in this object's space
        IPPlayerMatrix toLocal;
        toLocal = m_frame->modelling;
        MatrixInvert(&toLocal);
        Vector3 direction = *a_direction;
        RotateVector(&toLocal, &direction);
        Normalize(&direction);
        Normalize(a_up);
        direction = Cross(a_up, direction);
        Normalize(&direction);
        LookAlong(effect, direction, a_up);
    }
}
