// The file name is made up (the original's isn't known).
// IThink_ClimbRope, the HangingRope's think part: steps the rope and the climber (RopeClimber),
// places the object at the rope's end, plays the climbing animations and reports touches.
// The script functions', animations' and bone's names are real; the other names are made up.
// A leftover: no level places a HangingRope.
#include "game/objects/IThink_ClimbRope.h"
#include "game/effects/FxP2P.h"
#include "game/objects/HangingRope.h"
#include "game/util/RenderMatrix.h"
#include "engine/objects/parts/Module.h"
#include "engine/memory/EngineHeap.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/physics/CollisionObject.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/files/ResourceSystem.h"
#include "engine/math/Origin.h"
#include "engine/world/World.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "engine/math/VectorSet.h"
#include <math.h>
#include <new>

// FxP2P.cpp: whether drawing sets the render states (0 every time, -1 this time only)
extern signed char g_p2pStateFlag;

// Limits
#pragma explicit_zero_data on
int g_minRopeLinksDown = 0;
float g_minSwingRightWeight = 0.0f;
#pragma explicit_zero_data off
float g_maxSwingRightWeight = 1.0f;
#pragma explicit_zero_data on
float g_minSwingLeftWeight = 0.0f;
#pragma explicit_zero_data off
float g_maxSwingLeftWeight = 1.0f;

// This unit has its own copy
inline Vector3::Vector3() {}

// 0x800C2C64
IThink_ClimbRope::~IThink_ClimbRope() {
    if (m_rope != 0) {
        delete m_rope;
    }
    if (m_climber != 0) {
        delete m_climber;
    }
}

// 0x800C2D28
IThink* CreateIThink_ClimbRope(GameObject* a_object, ClimbRopeData* a_data) {
    IThink_ClimbRope* part = (IThink_ClimbRope*)MemAlloc(sizeof(IThink_ClimbRope), 0);
    new (part) IThink_ClimbRope;
    part->SetOwner(a_object);
    // Never used, but the original makes them
    String unused1;
    String unused2;
    String unused3;
    part->m_climber = new RopeClimber(part);
    part->m_climber->SetClimbSpeed(a_data->m_climbSpeed);
    part->m_climber->SetSwingDrag(a_data->m_swingDrag);
    part->m_climber->SetSwingFriction(a_data->m_swingFriction);
    part->m_climber->SetGravity(&a_data->m_gravity);
    part->m_rope = new Rope(a_data->m_linkCount, &a_data->m_gravity, a_data->m_linkLength,
                            a_data->m_iterations);
    part->m_linkLength = a_data->m_linkLength;
    part->m_ropeLength = (float)a_data->m_linkCount * a_data->m_linkLength;
    return part;
}

// 0x800C2F68
void IThink_ClimbRope::Release() {
    this->~IThink_ClimbRope();
    MemFree(this);
}

// 0x800C2FAC
void IThink_ClimbRope::Update(float a_dt) {
    if (m_isLaidOut || LayOutRope()) {
        m_climber->Update(a_dt);
        m_rope->Step(a_dt);
        // The links above the climber hang straight towards it
        float distance = m_climber->GetDistance();
        float length = m_linkLength;
        int links = (int)(distance / length);
        if (m_climber->GetDistance() - (float)links * length > length / 2) {
            links++;
        }
        links = Clamp(links, g_minRopeLinksDown, (int)m_rope->m_points.m_size - 1);
        for (int i = 1; i <= links; i++) {
            m_rope->m_points[i] = m_rope->m_start + -m_climber->GetDirection(false) * (float)i * m_linkLength;
        }
        if (m_climber->GetDistance() > 0.01f) {
            // Moves the object to the end of the rope
            RenderMatrix matrix(GetRenderMatrix(GetRopeObject()));
            Vector3 up(0.0f, 0.0f, 1.0f);
            Vector3 right;
            SetCross(right, up, m_climber->GetDirection(false));
            Vector3 top = Cross(right, up);
            matrix.m_matrix.right.x = right.x;
            matrix.m_matrix.right.y = right.y;
            matrix.m_matrix.right.z = right.z;
            matrix.m_matrix.up.x = top.x;
            matrix.m_matrix.up.y = top.y;
            matrix.m_matrix.up.z = top.z;
            matrix.m_matrix.at.x = up.x;
            matrix.m_matrix.at.y = up.y;
            matrix.m_matrix.at.z = up.z;
            Vector3 hold = g_origin;
            IHierarchy* tree = GetRopeObject()->GetOrCreateHierarchy();
            if (tree != 0) {
                int bone = tree->FindBoneId("bob_connect");
                if (bone != -1) {
                    hold = GetRopeObject()->m_animate->GetBonePosition(bone, true);
                }
            }
            Vector3 pos = m_rope->m_start + -m_climber->GetDirection(false) * m_climber->GetDistance() - hold;
            SetPosition(matrix, pos);
            SetObjectTransform(GetRopeObject(), matrix);
        }
        m_animController.BeginUpdate(GetRopeObject()->m_animate);
        m_anims[ANIM_HANG].m_weight = 1.0f;
        float moved = m_climber->GetMoved();
        if (moved > 0.001f) {
            GetRopeObject()->m_animate->SetSpeed((moved / a_dt) / 1.2f, BONE_SET_WALK);
            m_anims[ANIM_CLIMB_DOWN].m_weight = 1.0f;
            m_anims[ANIM_HANG].m_weight = -1.0f;
        } else if (moved < -0.001f) {
            GetRopeObject()->m_animate->SetSpeed((fabsf(moved) / a_dt) / 1.2f, BONE_SET_WALK);
            m_anims[ANIM_CLIMB_UP].m_weight = 1.0f;
            m_anims[ANIM_HANG].m_weight = -1.0f;
        }
        if (fabsf(moved / a_dt) < 0.1f ||
            (m_anims[ANIM_CLIMB_UP].m_weight < 0.0f && m_anims[ANIM_CLIMB_DOWN].m_weight < 0.0f)) {
            float sway = m_climber->GetSideInput();
            if (sway > 0.001f || m_anims[ANIM_SWING_RIGHT].m_lastWeight > 0.001f) {
                float weight = 0.2f * (sway - m_anims[ANIM_SWING_RIGHT].m_lastWeight) +
                    m_anims[ANIM_SWING_RIGHT].m_lastWeight;
                weight = Clamp(weight, g_minSwingRightWeight, g_maxSwingRightWeight);
                m_anims[ANIM_SWING_RIGHT].m_weight = weight;
                m_anims[ANIM_HANG].m_weight = 1.0f - weight;
            } else if (sway < -0.001f || m_anims[ANIM_SWING_LEFT].m_lastWeight > 0.001f) {
                float weight = 0.2f * (fabsf(sway) - m_anims[ANIM_SWING_LEFT].m_lastWeight) +
                    m_anims[ANIM_SWING_LEFT].m_lastWeight;
                weight = Clamp(weight, g_minSwingLeftWeight, g_maxSwingLeftWeight);
                m_anims[ANIM_SWING_LEFT].m_weight = weight;
                m_anims[ANIM_HANG].m_weight = 1.0f + weight;
            }
        }
        m_animController.EndUpdate();
        CheckTracked();
    }
}

// 0x800C35D0
bool IThink_ClimbRope::Activate() {
    IAnimate* anim = GetRopeObject()->m_animate;
    if (anim != 0) {
        anim->m_controller = &m_animController;
    }
    HangingRope* rope = static_cast<HangingRope*>(GetRopeObject());
    if (rope != 0 && rope->m_meshName.CStr() != 0) {
        ResourceFile* resource = FindResource(rope->m_meshName.CStr());
        if (resource != 0) {
            m_mesh = static_cast<FxP2P*>(resource->GetData());
            m_mesh->SetSegmentCount(m_rope->m_points.m_size - 1);
            m_mesh->m_keepPoints = 1;
        }
    }
    return true;
}

// 0x800C3668
void IThink_ClimbRope::Deactivate() {
    m_mesh = 0;
}

// 0x800C3674
void NameClimbRopeAnims(void* a_part) {
    IThink_ClimbRope* part = static_cast<IThink_ClimbRope*>(a_part);
    part->m_anims[IThink_ClimbRope::ANIM_HANG].m_flags = ANIM_CYCLE | ANIM_NO_ROOT_Y;
    part->m_anims[IThink_ClimbRope::ANIM_HANG].m_name = "Hang";
    part->m_anims[IThink_ClimbRope::ANIM_SLIDE].m_flags = ANIM_CYCLE | ANIM_NO_ROOT_Y;
    part->m_anims[IThink_ClimbRope::ANIM_SLIDE].m_name = "Slide";
    part->m_anims[IThink_ClimbRope::ANIM_CLIMB_UP].m_flags = ANIM_CYCLE | ANIM_NO_ROOT_Y;
    part->m_anims[IThink_ClimbRope::ANIM_CLIMB_UP].m_name = "ClimbUp";
    part->m_anims[IThink_ClimbRope::ANIM_CLIMB_DOWN].m_flags = ANIM_CYCLE | ANIM_NO_ROOT_Y;
    part->m_anims[IThink_ClimbRope::ANIM_CLIMB_DOWN].m_name = "ClimbDown";
    part->m_anims[IThink_ClimbRope::ANIM_SWING_LEFT].m_flags = ANIM_CYCLE | ANIM_NO_ROOT_Y;
    part->m_anims[IThink_ClimbRope::ANIM_SWING_LEFT].m_name = "SwingLeft";
    part->m_anims[IThink_ClimbRope::ANIM_SWING_RIGHT].m_flags = ANIM_CYCLE | ANIM_NO_ROOT_Y;
    part->m_anims[IThink_ClimbRope::ANIM_SWING_RIGHT].m_name = "SwingRight";
}

// 0x800C3744
bool IThink_ClimbRope::LayOutRope() {
    if (m_isLaidOut) {
        return true;
    }
    HangingRope* rope = static_cast<HangingRope*>(GetRopeObject());
    if (rope == 0) {
        return false;
    }
    GameObject* anchor = rope->m_world->FindObject(rope->m_anchorName.CStr());
    if (anchor == 0) {
        return false;
    }
    RwMatrixTag* ltm = RwFrameGetLTM(anchor->m_frame);
    Vector3 top(ltm->pos);
    float total = m_linkLength * (float)m_rope->m_points.m_size;
    Vector3 bottom = top - Vector3(0.0f, total, 0.0f);
    m_rope->Reset(&top, &bottom);
    m_rope->m_holdEnd = false;
    m_climber->SetAnchor(&m_rope->m_start);
    m_climber->SetMinDistance(1.0f);
    m_climber->SetMaxDistance(total);
    m_climber->SetDistance(m_ropeLength);
    for (int i = 0; i < (int)m_rope->m_points.m_size; i++) {
        m_rope->m_points[i] = top - Vector3(0.0f, (float)i * m_linkLength, 0.0f);
    }
    m_isLaidOut = true;
    return true;
}

// 0x800C38F4
void IThink_ClimbRope::CheckTracked() {
    for (int i = 0; i < (int)m_tracked.m_size; i++) {
        GameObject* other = LookUpHandle(m_tracked.m_data[i].m_object);
        if (other == 0) {
            RemoveTracked(i);
            i--;
        } else {
            ICollide* theirs = other->m_collide;
            ICollide* mine = GetRopeObject()->m_collide;
            Vector3 myPos = PositionOf(GetRopeObject());
            myPos += mine->m_offset * 0.5f;
            Vector3 mySize = mine->m_object->m_extent;
            Vector3 theirPos = PositionOf(other);
            theirPos += theirs->m_offset * 0.5f;
            if (BoxesOverlap(myPos, mySize, theirPos, theirs->m_object->m_extent + m_tracked.m_data[i].m_size)) {
                IScript* script = GetRopeObject()->m_script;
                if (script != 0) {
                    if (gmCallScript::BeginObject(m_tracked.m_data[i].m_function.CStr(), &script->m_table,
                                                  script->GetUserObject(), true)) {
                        gmCallScript::Thread()->m_user = (int)other;
                        gmCallScript::End();
                    }
                    RemoveTracked(i);
                    i--;
                }
            }
        }
    }
}

// 0x800C3D80
void UpdateClimbRopeMesh(IThink* a_part) {
    IThink_ClimbRope* rope = static_cast<IThink_ClimbRope*>(a_part->IComponent::m_owner->m_think);
    if (rope->m_mesh != 0) {
        g_p2pStateFlag = -1;
        FxP2PPoint* mesh = rope->m_mesh->GetPoints(0);
        for (int i = 0; i < (int)rope->m_rope->m_points.m_size; i++) {
            mesh[i] = rope->m_rope->m_points[i];
        }
        rope->m_mesh->Draw();
        g_p2pStateFlag = 0;
    }
}

// 0x800C3E30
// AddTrackingObject(function, object, x, y, z): calls function when the object touches the
// climber; x, y, z are added to the climber's half size
int gmfAddTrackingObject(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(5);
    GM_CHECK_STRING_PARAM(name, 0);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, target, 1);
    GM_CHECK_FLOAT_PARAM(sizeX, 2);
    GM_CHECK_FLOAT_PARAM(sizeY, 3);
    GM_CHECK_FLOAT_PARAM(sizeZ, 4);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThink_ClimbRope* rope = static_cast<IThink_ClimbRope*>(object->m_think);
    if (rope == 0) {
        return GM_EXCEPTION;
    }
    ClimbRopeTracked track;
    track.m_function = name;
    track.m_object = GameObjectHandle(target);
    track.m_size.x = sizeX;
    track.m_size.y = sizeY;
    track.m_size.z = sizeZ;
    rope->m_tracked.Add(track);
    return GM_OK;
}

// 0x800C40DC
// RemoveTrackingObject(object)
int gmfRemoveTrackingObject(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, target, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThink_ClimbRope* rope = static_cast<IThink_ClimbRope*>(object->m_think);
    if (rope == 0) {
        return GM_EXCEPTION;
    }
    GameObjectHandle handle(target);
    for (int i = 0; i < (int)rope->m_tracked.m_size; i++) {
        if (rope->m_tracked[i].m_object == handle) {
            rope->RemoveTracked(i);
            break;
        }
    }
    return GM_OK;
}

// 0x800C4250
// LockController(lock): ignore the pad
int gmfLockController(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(lock, 0);
    HangingRope* rope = (HangingRope*)a_thread->ThisUser_NoChecks();
    if (rope == 0) {
        return GM_EXCEPTION;
    }
    rope->m_isControllerLocked = lock != 0;
    return GM_OK;
}

// 0x800C42C8
// ControllerInput(x, y): the stick to use while the pad is locked
int gmfControllerInput(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_FLOAT_PARAM(stickX, 0);
    GM_CHECK_FLOAT_PARAM(stickY, 1);
    HangingRope* rope = (HangingRope*)a_thread->ThisUser_NoChecks();
    if (rope == 0) {
        return GM_EXCEPTION;
    }
    rope->m_inputX = stickX;
    rope->m_inputY = stickY;
    return GM_OK;
}

// 0x800C43CC
// SetController(pad)
int gmfSetController(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(pad, 0);
    HangingRope* rope = (HangingRope*)a_thread->ThisUser_NoChecks();
    if (rope == 0) {
        return GM_EXCEPTION;
    }
    rope->m_controller = pad;
    return GM_OK;
}

// 0x800C4438
// KnockClimber(duration, speed): knocks the climber along the rope
int gmfKnockClimber(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_FLOAT_PARAM(duration, 0);
    GM_CHECK_FLOAT_PARAM(speed, 1);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThink_ClimbRope* rope = static_cast<IThink_ClimbRope*>(object->m_think);
    if (rope == 0) {
        return GM_EXCEPTION;
    }
    rope->m_climber->KnockClimber(duration, speed);
    return GM_OK;
}

// 0x800C4560
// IsClimberKnocked()
int gmfIsClimberKnocked(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThink_ClimbRope* rope = static_cast<IThink_ClimbRope*>(object->m_think);
    if (rope == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(rope->m_climber->IsClimberKnocked());
    return GM_OK;
}

// 0x800C4608
// GetSwingDirection(): 1, -1 or 0
int gmfGetSwingDirection(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThink_ClimbRope* rope = static_cast<IThink_ClimbRope*>(object->m_think);
    if (rope == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(rope->m_climber->GetSwingDirection());
    return GM_OK;
}

// 0x800C46AC
// GetRotationAngle(): in degrees
int gmfGetRotationAngle(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThink_ClimbRope* rope = static_cast<IThink_ClimbRope*>(object->m_think);
    if (rope == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(57.295776f * rope->m_climber->GetRotationAngle());
    return GM_OK;
}

// 0x800C4758
// SetAngularVelocity(degrees per second)
int gmfSetAngularVelocity(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(speed, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return GM_EXCEPTION;
    }
    IThink_ClimbRope* rope = static_cast<IThink_ClimbRope*>(object->m_think);
    if (rope == 0) {
        return GM_EXCEPTION;
    }
    rope->m_climber->SetAngularVelocity(0.017453292f * speed);
    return GM_OK;
}

extern gmFunctionEntry s_climbRopeLib[10];

// 0x800C4834
void BindClimbRopeLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_climbRopeLib, ARRAY_SIZE(s_climbRopeLib));
}

gmFunctionEntry s_climbRopeLib[] = {
    {"AddTrackingObject", gmfAddTrackingObject},
    {"RemoveTrackingObject", gmfRemoveTrackingObject},
    {"LockController", gmfLockController},
    {"ControllerInput", gmfControllerInput},
    {"SetController", gmfSetController},
    {"KnockClimber", gmfKnockClimber},
    {"IsClimberKnocked", gmfIsClimberKnocked},
    {"GetSwingDirection", gmfGetSwingDirection},
    {"GetRotationAngle", gmfGetRotationAngle},
    {"SetAngularVelocity", gmfSetAngularVelocity},
};
