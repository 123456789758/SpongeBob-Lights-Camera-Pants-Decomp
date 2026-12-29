// Floor It: The think part of a car (a boatcar): it drives from the pad or by computer, collides
// with walls and cars, and updates the shadow and animations.
// The file name is made up (the original's isn't known). The FI_Car_ script functions' names are
// real; the rest are made up, and unknown things keep their address names.

#include "game/minigames/boatingschool/floorit/IThink_FI_Car.h"
#include "game/minigames/boatingschool/floorit/FICar.h"
#include "game/minigames/boatingschool/floorit/IThink_FI_Manager.h"
#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/camera/CameraMode.h"
#include "game/players/IThinkPlayer.h"
#include "engine/physics/CollisionMeshData.h"
#include "engine/physics/ZoneCollisionWorld.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IPfx.h"
#include "game/rendering/Viewport.h"
#include "engine/world/Zone.h"
#include "engine/input/Input.h"
#include "engine/memory/EngineHeap.h"
#include "game/UnlockIds.h"
#include "engine/physics/SphereTests.h"
#include "engine/world/World.h"
#include "engine/util/Construct.h"
#include "engine/macros.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "engine/world/ObjectWorld.h"
#include "engine/math/VectorSet.h"

extern Input* g_input;

// The engine's sphere tests take the other vector type (as in CollisionSphere.cpp)
#define VEC(vector) reinterpret_cast<Vector3Inline*>(vector)
void MatrixInvert(RwMatrixTag* matrix);
void MatrixPrepend(RwMatrixTag* matrix, const RwMatrixTag* other);

inline Vector3::Vector3() {}

// The frame matrix of an object
static inline const IThink_FI_CarMatrix& GetCarMatrix(const GameObject* object)
{
    return reinterpret_cast<const IThink_FI_CarMatrix&>(object->m_frame->modelling);
}

// Turns a point by the matrix and adds its position
static inline void TransformPoint(Vector3* point, const IThink_FI_CarMatrix& matrix)
{
    float outZ, outY, outX;
    outX = matrix.m_pos.x + (point->x * matrix.m_right.x + point->y * matrix.m_up.x + point->z * matrix.m_at.x);
    outY = matrix.m_pos.y + (point->x * matrix.m_right.y + point->y * matrix.m_up.y + point->z * matrix.m_at.y);
    outZ = matrix.m_pos.z + (point->x * matrix.m_right.z + point->y * matrix.m_up.z + point->z * matrix.m_at.z);
    point->x = outX;
    point->y = outY;
    point->z = outZ;
}

static inline Vector3 Scaled(const RwV3d& vector, float scale)
{
    Vector3 result;
    result.x = vector.x * scale;
    result.y = vector.y * scale;
    result.z = vector.z * scale;
    return result;
}

static inline void SetVector(Vector3* out, float offsetX, float offsetY, float offsetZ)
{
    out->x = offsetX;
    out->y = offsetY;
    out->z = offsetZ;
}

static inline void ScaleVector(Vector3* out, const Vector3& vector, float scale)
{
    SetVector(out, vector.x * scale, vector.y * scale, vector.z * scale);
}

static inline void ClearPosition(IThink_FI_CarMatrix* matrix)
{
    matrix->m_pos.x = 0.0f;
    matrix->m_pos.y = 0.0f;
    matrix->m_pos.z = 0.0f;
}

static inline void GetInverse(IThink_FI_CarMatrix* out, const IThink_FI_CarMatrix& matrix)
{
    *out = matrix;
    MatrixInvert(&out->rw);
}

// Zero stays zero
// Its own, not Vector3Normalize.h's, which changes the code here
static inline void MakeUnitVector(Vector3* vector)
{
    float length = Length(*vector);
    if (length == 0.0f) {
        vector->x = vector->y = vector->z = 0.0f;
    } else {
        *vector *= 1.0f / length;
    }
}

// Between from (fraction 0) and to (fraction 1)
static inline void BlendVectors(Vector3* out, const Vector3& from,
                                const Vector3& to, float fraction)
{
    *out = to * fraction;
    *out += from * (1.0f - fraction);
}

// Brings value closer to 0 by rate * dt
static inline void SlowDown(float* value, float rate, float dt)
{
    if (fabsf(*value) > rate * dt) {
        if (*value > 0.0f) {
            *value -= rate * dt;
        } else {
            *value += rate * dt;
        }
    } else {
        *value = 0.0f;
    }
}

// Turns the matrix about its up axis
static inline void TurnAboutUp(IThink_FI_CarMatrix* matrix, float angle)
{
    float sine = sinf(angle);
    float cosine = cosf(angle);
    float rightX = matrix->m_right.x;
    matrix->m_right.x = matrix->m_right.x * cosine + matrix->m_at.x * -sine;
    matrix->m_at.x = rightX * sine + matrix->m_at.x * cosine;
    float rightY = matrix->m_right.y;
    matrix->m_right.y = matrix->m_right.y * cosine + matrix->m_at.y * -sine;
    matrix->m_at.y = rightY * sine + matrix->m_at.y * cosine;
    float rightZ = matrix->m_right.z;
    matrix->m_right.z = matrix->m_right.z * cosine + matrix->m_at.z * -sine;
    matrix->m_at.z = rightZ * sine + matrix->m_at.z * cosine;
}

// The think part of the object a script function was called on (NULL if it isn't a car)
static inline IThink_FI_Car* GetThisCar(gmThread* a_thread)
{
    GameObject* object = static_cast<GameObject*>(a_thread->ThisUser_NoChecks());
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_FI_CAR) {
        return 0;
    }
    return static_cast<IThink_FI_Car*>(object->m_think);
}

// 0x80201614
IThink_FI_Car::IThink_FI_Car()
{
    m_scriptedState = 0;
}

// 0x802017D4
IThink_FI_Car::~IThink_FI_Car()
{
}

static void SetCarIdentity(IThink_FI_CarMatrix* matrix)
{
    matrix->m_right.x = 1.0f;
    matrix->m_up.x = 0.0f;
    matrix->m_at.x = 0.0f;
    matrix->m_pos.x = 0.0f;
    matrix->m_right.y = 0.0f;
    matrix->m_up.y = 1.0f;
    matrix->m_at.y = 0.0f;
    matrix->m_pos.y = 0.0f;
    matrix->m_right.z = 0.0f;
    matrix->m_up.z = 0.0f;
    matrix->m_at.z = 1.0f;
    matrix->m_pos.z = 0.0f;
    matrix->m_flags = 0;
    matrix->m_pad1 = 0;
    matrix->m_pad2 = 0;
    matrix->m_pad3 = 0;
}

// 0x80201858
IThink_FI_Car* CreateIThink_FI_Car(FICar* a_object, IThink_FI_CarData* a_data)
{
    IThink_FI_Car* car = static_cast<IThink_FI_Car*>(MemAlloc(sizeof(IThink_FI_Car), 0));
    ConstructAt(car);
    car->SetOwner(a_object);
    bool attach = true;
    if (a_data->m_isHeavy != 0) {
        attach = false;
    }
    car->SetUp(a_data, attach);
    car->m_managerName = a_data->m_managerName;
    car->m_halfLength = a_data->m_halfLength;
    car->m_width = a_data->m_width;
    car->m_noseLength = a_data->m_noseLength;
    car->m_centerOffset = a_data->m_centerOffset;
    car->m_isHeavy = a_data->m_isHeavy;
    car->m_acceleration = a_data->m_acceleration;
    car->m_throttleGrip = a_data->m_throttleGrip;
    car->m_brakeDeceleration = a_data->m_brakeDeceleration;
    car->m_maxTurnSpeed = 0.017453292f * a_data->m_maxTurnSpeed;
    car->m_steerSpeed = 0.017453292f * a_data->m_steerSpeed;
    car->m_fullGripSpeed = a_data->m_fullGripSpeed;
    car->m_rollingFriction = a_data->m_rollingFriction;
    car->m_forwardDrag = a_data->m_forwardDrag;
    car->m_sideFriction = a_data->m_sideFriction;
    car->m_turnSlowdown = a_data->m_turnSlowdown;
    car->m_spinFriction = a_data->m_spinFriction;
    car->m_spinDrag = a_data->m_spinDrag;
    car->m_velocityTurnRatio = a_data->m_velocityTurnRatio;
    car->m_powerSlideDuration = a_data->m_powerSlideDuration;
    car->m_slideGripScale = a_data->m_slideGripScale;
    car->m_slideSpin = a_data->m_slideSpin;
    car->m_slideExitPush = a_data->m_slideExitPush;
    car->m_wallBounce = a_data->m_wallBounce;
    car->m_wallSpin = a_data->m_wallSpin;
    car->m_wallPush = a_data->m_wallPush;
    car->m_carBounce = a_data->m_carBounce;
    car->m_carSpin = a_data->m_carSpin;
    car->m_carPush = a_data->m_carPush;
    car->m_heavyPush = a_data->m_heavyPush;
    car->unk56C = a_data->unk140;
    car->unk570 = a_data->unk144;
    car->m_boostAcceleration = a_data->m_boostAcceleration;
    car->m_boostDuration = a_data->m_boostDuration;
    car->m_defaultBoostAcceleration = car->m_boostAcceleration;
    car->m_defaultBoostDuration = car->m_boostDuration;
    car->unk584 = a_data->unk150;
    car->m_rollPerSideSpeed = a_data->m_rollPerSideSpeed;
    car->m_bobRate1 = a_data->m_bobRate1;
    car->m_bobRate2 = a_data->m_bobRate2;
    car->m_bobSize = a_data->m_bobSize;
    car->m_engine.m_shadowTemplateName = a_data->m_shadowTemplateName;
    car->m_motion.m_gooDrag = a_data->m_gooDrag;
    car->m_motion.m_offRoadDrag = a_data->m_offRoadDrag;
    car->m_motion.m_offRoadBobScale = a_data->m_offRoadBobScale;
    car->m_pivotOffset = a_data->m_pivotOffset;
    car->m_matrix = GetCarMatrix(a_object);
    car->m_areSpheresUpdated = false;
    BindFICarLib(g_scriptMachine);
    return car;
}

// 0x80201AF4
void IThink_FI_Car::Release()
{
    this->~IThink_FI_Car();
    MemFree(this);
}

// 0x80201B38
// Joins the race and lays the collision spheres out over the car, in two rows
bool IThink_FI_Car::Activate()
{
    bool result = IThinkPlayer::Activate();
    GameObject* race = GetPlayerObject()->m_world->FindObject(m_managerName);
    if (race != 0 && race->GetType() == GOT_FI_MANAGER) {
        m_manager = race;
        IThink_FI_Manager* director = static_cast<IThink_FI_Manager*>(race->m_think);
        director->AddRacer(GameObjectHandle(GetPlayerObject()));
    }
    float step = 2.0f * m_halfLength / 13.0f;
    float rowZ = m_halfLength - step;
    for (int i = 0; i < ARRAY_SIZE(m_spheres); i++) {
        float radius = m_width / 2.0f;
        float sphereZ = rowZ;
        if (i % 2 != 0) {
            sphereZ = rowZ + step;
        }
        float noseStart = m_halfLength - m_noseLength;
        if (sphereZ > noseStart) {
            radius *= 1.0f - (sphereZ - noseStart) / m_noseLength;
        } else if (i >= 10) {
            radius *= 0.8f;
        }
        if (radius < 0.707f * step) {
            sphereZ -= (0.707f * step - radius) / 0.707f;
        }
        if (i % 2 != 0) {
            m_spheres[i].m_offset = Vector3(-1.0f * radius, 0.25f + m_width / 2.0f, sphereZ);
        } else {
            m_spheres[i].m_offset = Vector3(radius, 0.25f + m_width / 2.0f, sphereZ);
        }
        m_spheres[i].m_offset.z -= m_centerOffset;
        m_spheres[i].m_radius = radius;
        rowZ -= step;
    }
    return result;
}

// 0x80201CE4
void IThink_FI_Car::Deactivate()
{
    IThinkPlayer::Deactivate();
}

// 0x80201D04
void IThink_FI_Car::NameAnimations()
{
    m_anims[FI_ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[FI_ANIM_IDLE].m_name = "Idle";
    m_anims[FI_ANIM_TURN_L].m_flags = ANIM_CYCLE;
    m_anims[FI_ANIM_TURN_L].m_name = "TurnL";
    m_anims[FI_ANIM_TURN_R].m_flags = ANIM_CYCLE;
    m_anims[FI_ANIM_TURN_R].m_name = "TurnR";
    m_anims[FI_ANIM_FAST_IDLE].m_flags = ANIM_CYCLE;
    m_anims[FI_ANIM_FAST_IDLE].m_name = "FastIdle";
    m_anims[FI_ANIM_FAST_TURN_L].m_flags = ANIM_CYCLE;
    m_anims[FI_ANIM_FAST_TURN_L].m_name = "FastTurnL";
    m_anims[FI_ANIM_FAST_TURN_R].m_flags = ANIM_CYCLE;
    m_anims[FI_ANIM_FAST_TURN_R].m_name = "FastTurnR";
    m_anims[FI_ANIM_SPINNING].m_flags = ANIM_CYCLE;
    m_anims[FI_ANIM_SPINNING].m_name = "Spinning";
}

// 0x80201DF0
void IThink_FI_Car::UpdateAnimations()
{
    GameObject* object = GetPlayerObject();
    m_animController.BeginUpdate(object->m_animate);
    bool spinning = !m_motion.m_isThrottleEnabled;
    if (!spinning && m_motion.m_forcedSpinTime > 0.000001f) {
        if (m_motion.m_velocity.LengthSquared() > 0.000001f) {
            Vector3 direction = m_motion.m_velocity;
            MakeUnitVector(&direction);
            const RwV3d& forward = object->m_frame->modelling.at;
            spinning = forward.x * direction.x + forward.y * direction.y + forward.z * direction.z < 0.866f;
        }
    }
    if (spinning) {
        m_anims[FI_ANIM_SPINNING].m_weight = 1.0f;
    } else if (m_motion.m_forwardSpeed > 0.5f * m_acceleration) {
        if (m_motion.m_steering > 0.5f) {
            m_anims[FI_ANIM_FAST_TURN_L].m_weight = 1.0f;
        } else if (m_motion.m_steering < -0.5f) {
            m_anims[FI_ANIM_FAST_TURN_R].m_weight = 1.0f;
        } else {
            m_anims[FI_ANIM_FAST_IDLE].m_weight = 1.0f;
        }
    } else if (m_motion.m_steering > 0.5f) {
        m_anims[FI_ANIM_TURN_L].m_weight = 1.0f;
    } else if (m_motion.m_steering < -0.5f) {
        m_anims[FI_ANIM_TURN_R].m_weight = 1.0f;
    } else {
        m_anims[FI_ANIM_IDLE].m_weight = 1.0f;
    }
    m_animController.EndUpdate();
}

// Turns an identity matrix into a rotation about z
static inline void SetRotationZAngle(IThink_FI_CarMatrix* matrix, float angle) {
    float sine = sin(angle);
    float cosine = cos(angle);
    matrix->m_right.x = cosine;
    matrix->m_right.y = sine;
    matrix->m_up.y = cosine;
    matrix->m_up.x = -sine;
}
static inline void MakeRotationZ(IThink_FI_CarMatrix* matrix, float angle) {
    SetCarIdentity(matrix);
    SetRotationZAngle(matrix, angle);
}

// 0x8020205C
void IThink_FI_Car::Update(float a_dt)
{
    bool wasThrottleOpen = m_engine.m_isThrottleOpen;
    m_engine.m_isThrottleOpen = false;
    ApplyFriction(a_dt);
    if (m_scriptedState != 1) {
        Drive(a_dt);
    } else {
        Coast(a_dt);
    }
    Move(a_dt);
    UpdateBody(a_dt);
    UpdateShadow();
    UpdateAnimations();
    UpdateEffects(a_dt);
    m_engine.m_propellerAngle = m_engine.m_propellerSpeed * a_dt + m_engine.m_propellerAngle;
    m_engine.m_propellerAngle = fmod(m_engine.m_propellerAngle, 2.0f * 3.1415927f);
    if (m_engine.m_isThrottleOpen) {
        if (m_engine.m_propellerSpeed < m_engine.m_maxPropellerSpeed) {
            float change = m_engine.m_maxPropellerSpeed - m_engine.m_propellerSpeed;
            change *= a_dt / 0.25f;
            m_engine.m_propellerSpeed += change;
            if (m_engine.m_propellerSpeed > m_engine.m_maxPropellerSpeed) {
                m_engine.m_propellerSpeed = m_engine.m_maxPropellerSpeed;
            }
        }
        if (!wasThrottleOpen) {
            GameObject* effect = GetObject(m_engine.m_throttleEffect);
            if (effect == 0) {
                m_engine.m_isThrottleOpen = false;
                // The effect is a child of the car's first child model
                IHierarchy* model = GetPlayerObject()->GetOrCreateHierarchy()->GetFirstChild();
                if (model != 0) {
                    while (model != 0 && model->GetOwner()->GetType() != GOT_MODEL_OBJECT) {
                        model = model->GetNextSibling();
                    }
                    if (model != 0) {
                        IHierarchy* child = model->GetFirstChild();
                        for (; child != 0; child = child->GetNextSibling()) {
                            GameObject* childObject = child->GetOwner();
                            if (childObject->GetType() == GOT_SCRIPTED_OBJECT && childObject->m_render != 0 &&
                                childObject->m_render->GetType() == 4) {
                                m_engine.m_throttleEffect = child->GetOwner();
                                break;
                            }
                        }
                    }
                }
            } else {
                CallScript("OnThrottleOpen");
                if (effect->m_render != 0) {
                    static_cast<IPfx*>(effect->m_render)->SetEmitting(true);
                }
            }
        }
    } else {
        if (m_engine.m_propellerSpeed > 0.0f) {
            float change = m_engine.m_propellerSpeed;
            change *= a_dt / 0.25f;
            m_engine.m_propellerSpeed -= change;
            if (m_engine.m_propellerSpeed < 0.0f) {
                m_engine.m_propellerSpeed = 0.0f;
            }
        }
        if (wasThrottleOpen) {
            GameObject* effect = GetObject(m_engine.m_throttleEffect);
            if (effect == 0) {
                m_engine.m_isThrottleOpen = true;
            } else {
                CallScript("OnThrottleClose");
                if (effect->m_render != 0) {
                    static_cast<IPfx*>(effect->m_render)->SetEmitting(false);
                }
            }
        }
    }
    GameObject* propeller = GetObject(m_engine.m_propeller);
    if (propeller == 0) {
        IHierarchy* child = GetPlayerObject()->GetOrCreateHierarchy()->GetFirstChild();
        if (child != 0) {
            while (child != 0 && child->GetOwner()->GetType() != GOT_MODEL_OBJECT) {
                child = child->GetNextSibling();
            }
            if (child != 0) {
                for (IHierarchy* node = child->GetFirstChild(); node != 0; node = node->GetNextSibling()) {
                    GameObject* childObject = node->GetOwner();
                    if (childObject->GetType() == GOT_MODEL_OBJECT) {
                        m_engine.m_propeller = childObject;
                        break;
                    }
                }
            }
        }
    } else {
        IThink_FI_CarMatrix matrix = GetCarMatrix(propeller);
        Vector3 position(matrix.m_pos);
        MakeRotationZ(&matrix, m_engine.m_propellerAngle);
        matrix.m_pos.x = position.x;
        matrix.m_pos.y = position.y;
        matrix.m_pos.z = position.z;
        matrix.m_flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(propeller->m_frame, &matrix.rw, 0);
    }
}

// 0x80202624
void IThink_FI_Car::ResetMotion()
{
    m_motion.m_velocity.x = 0.0f;
    m_motion.m_velocity.y = 0.0f;
    m_motion.m_velocity.z = 0.0f;
    m_motion.m_spinSpeed = 0.0f;
    m_motion.m_turnSpeed = 0.0f;
    m_motion.m_forwardSpeed = 0.0f;
    m_motion.m_sideSpeed = 0.0f;
    m_motion.m_boostTime = -1.0f;
    m_motion.unk40 = unk56C;
    m_motion.m_targetSteering = 0.0f;
    m_motion.m_steering = 0.0f;
    m_motion.m_isThrottleEnabled = true;
    m_matrix = GetCarMatrix(GetPlayerObject());
    ICollide* collision = GetPlayerObject()->m_collide;
    if (collision != 0) {
        ZoneCollisionWorld* world = GetPlayerObject()->m_world->m_collisionWorld;
        if (world != 0) {
            world->RemoveObject(collision->m_object);
            const RwV3d& objectPos = GetPlayerObject()->m_frame->modelling.pos;
            unsigned int key = (unsigned int)GetPlayerObject()->m_zones[0];
            Vector3 position(objectPos.x + collision->m_offset.x, objectPos.y + collision->m_offset.y,
                             objectPos.z + collision->m_offset.z);
            collision->m_object->SetPosition(&position);
            Vector3 margin(0.5f, 0.5f, 0.5f);
            if (!world->AddObjectAtFreeSpot(collision->m_object, &margin, key)) {
                Vector3 wideMargin(2.5f, 1.5f, 2.5f);
                world->AddObjectAtFreeSpot(collision->m_object, &wideMargin, key);
            }
        }
    }
}

// 0x802027F8
void IThink_FI_Car::OnNewLap()
{
    m_motion.unk40 += unk570;
}

// 0x8020280C
void IThink_FI_Car::ApplyFriction(float a_dt)
{
    if (a_dt < 0.000001f) {
        return;
    }
    IThink_FI_CarMatrix rotation = m_matrix;
    ClearPosition(&rotation);
    IThink_FI_CarMatrix inverse;
    GetInverse(&inverse, rotation);

    TransformPoint(&m_motion.m_velocity, inverse);
    m_motion.m_forwardSpeed = m_motion.m_velocity.z;
    m_motion.m_sideSpeed = m_motion.m_velocity.x;
    m_motion.m_velocity.y = 0.0f;

    SlowDown(&m_motion.m_velocity.x, m_sideFriction, a_dt);
    float grip = a_dt * (m_motion.m_velocity.x * GetCurveValue(FI_CURVE_SIDE_GRIP, false, m_difficulty));
    if (m_motion.m_powerSlideTime > 0.0f) {
        grip *= m_slideGripScale;
    } else if (!m_motion.m_isThrottleEnabled) {
        grip *= m_slideGripScale;
    }
    if (m_motion.m_forcedSpinTime > 0.000001f) {
        grip *= m_slideGripScale;
    }
    m_motion.m_velocity.x -= grip;

    SlowDown(&m_motion.m_velocity.z, m_rollingFriction, a_dt);
    float drag = a_dt * (m_forwardDrag * m_motion.m_velocity.z);
    m_motion.m_velocity.z -= drag;
    if (m_motion.m_powerSlideTime < 0.000001f) {
        float turnFraction = 1.0f - static_cast<float>(cos(m_motion.m_turnSpeed * a_dt));
        float lost = turnFraction * m_motion.m_velocity.z;
        lost *= m_turnSlowdown;
        if (fabsf(lost) > fabsf(m_motion.m_velocity.z)) {
            lost = m_motion.m_velocity.z;
        }
        m_motion.m_velocity.z -= lost;
    } else if (m_motion.m_powerSlideTime < 0.5f * m_powerSlideDuration) {
        bool gripsAgain = false;
        if (m_motion.m_velocity.x > 0.000001f) {
            gripsAgain = m_motion.m_turnSpeed > 0.5f * m_maxTurnSpeed;
        } else if (m_motion.m_velocity.x < -0.000001f) {
            gripsAgain = m_motion.m_turnSpeed < -0.5f * m_maxTurnSpeed;
        }
        if (gripsAgain) {
            m_motion.m_powerSlideTime = 0.000001f;
            float push = m_slideExitPush * fabsf(m_motion.m_velocity.x);
            m_motion.m_velocity.x *= 1.0f - m_slideExitPush;
            if (m_motion.m_velocity.z > 0.0f) {
                m_motion.m_velocity.z += push;
            } else {
                m_motion.m_velocity.z -= push;
            }
        }
    }
    TransformPoint(&m_motion.m_velocity, rotation);

    SlowDown(&m_motion.m_spinSpeed, m_spinFriction, a_dt);
    float spinDrag = a_dt * (m_spinDrag * m_motion.m_spinSpeed);
    m_motion.m_spinSpeed -= spinDrag;
    if (m_motion.m_forcedSpinTime > 0.000001f) {
        m_motion.m_spinSpeed += m_motion.m_forcedSpin;
        m_motion.m_forcedSpinTime -= a_dt;
    }
    if (m_engine.m_gooCount != 0) {
        const Vector3& velocity = m_motion.m_velocity;
        Vector3 loss = velocity * m_motion.m_gooDrag;
        loss *= a_dt;
        if (loss.LengthSquared() > velocity.LengthSquared()) {
            loss = velocity;
        }
        m_motion.m_velocity -= loss;
    }
    if (m_engine.m_isOffRoad || m_engine.m_isOnRippleStrip) {
        const Vector3& velocity = m_motion.m_velocity;
        Vector3 loss = velocity * m_motion.m_offRoadDrag;
        if (m_engine.m_isOnRippleStrip) {
            loss *= 0.5f;
        }
        loss *= a_dt;
        if (loss.LengthSquared() > velocity.LengthSquared()) {
            loss = velocity;
        }
        m_motion.m_velocity -= loss;
    }
}

// 0x80202E3C
void IThink_FI_Car::UpdateSpheres(float a_dt)
{
    if (!m_areSpheresUpdated) {
        m_areSpheresUpdated = true;
        IThink_FI_CarMatrix next = m_matrix;
        Vector3 middle(next.m_pos);
        middle += m_motion.m_velocity * a_dt;
        TurnAboutUp(&next, m_motion.m_turnSpeed * a_dt);
        // It turns round a point m_pivotOffset along from its middle
        Vector3 before(m_matrix.m_at);
        before *= m_pivotOffset;
        Vector3 after(next.m_at);
        after *= m_pivotOffset;
        after -= before;
        middle -= after;
        next.m_pos.x = middle.x;
        next.m_pos.y = middle.y;
        next.m_pos.z = middle.z;
        TurnAboutUp(&next, m_motion.m_spinSpeed * a_dt);
        Vector3 center(m_matrix.m_pos);
        for (int i = 0; i < ARRAY_SIZE(m_spheres); i++) {
            FI_CarSphere& sphere = m_spheres[i];
            sphere.m_from = sphere.m_offset;
            TransformPoint(&sphere.m_from, m_matrix);
            sphere.m_to = sphere.m_offset;
            TransformPoint(&sphere.m_to, next);
            Vector3 step = sphere.m_to - sphere.m_from;
            if (step.LengthSquared() > 0.0f) {
                Vector3 outward(sphere.m_to.x - center.x, 0.0f, sphere.m_to.z - center.z);
                step.y = 0.0f;
                sphere.m_isMovingForwards = Dot(outward, step) >= -0.000001f;
            } else {
                sphere.m_isMovingForwards = false;
            }
        }
    }
}

// 0x802032B8
float IThink_FI_Car::FindWallHit(float a_dt)
{
    ZoneCollisionWorld* world = GetCollisionWorld(GetPlayerObject());
    float hitTime = a_dt;
    int hitSphere = -1;
#if AVOID_UB
    Vector3 normal(0.0f, 0.0f, 0.0f);  // copied to m_wallNormal even with no hit
#else
    Vector3 normal;
#endif
    if (world != 0) {
        float radius = 1.1f * m_halfLength;
        Vector3 from(m_matrix.m_pos);
        from.y += 1.1f * radius;
        const Vector3& velocity = m_motion.m_velocity * 2.0f;
        Vector3 to = from + velocity * a_dt;
        CollisionHit hit;
        if (world->CastSphere(radius, &from, &to, &hit, GROUP_OBJECT | GROUP_PLAYER,
                              (unsigned int)GetPlayerObject()->m_zones[0])) {
            UpdateSpheres(a_dt);
            for (int i = 0; i < ARRAY_SIZE(m_spheres); i++) {
                FI_CarSphere& sphere = m_spheres[i];
                if (sphere.m_isMovingForwards &&
                    world->CastSphere(sphere.m_radius, &sphere.m_from, &sphere.m_to, &hit, GROUP_OBJECT | GROUP_PLAYER,
                                      (unsigned int)GetPlayerObject()->m_zones[0])) {
                    float time = hit.m_fraction * a_dt;
                    if (time < hitTime) {
                        hitTime = time;
                        hitSphere = i;
                        normal = hit.m_normal;
                    }
                }
            }
        }
    }
    m_motion.m_wallSphere = hitSphere;
    m_motion.m_wallNormal = normal;
    return hitTime;
}

static inline GameObject* GetCarObject(IThink_FI_Car* car) { return car->GetPlayerObject(); }

// 0x80203480
float IThink_FI_Car::FindCarHit(float a_time, float a_dt)
{
    m_motion.m_carSphere = -1;
    m_motion.m_hitRacer = -1;
    float hitTime = a_time;
    int j;
    GameObject* race = GetObject(m_manager);
    if (race != 0 && race->GetType() == GOT_FI_MANAGER) {
        float fraction = a_time / a_dt;
        IThink_FI_Manager* director = static_cast<IThink_FI_Manager*>(race->m_think);
        Vector3 ends[ARRAY_SIZE(m_spheres)];
        if (m_areSpheresUpdated) {
            for (int i = 0; i < ARRAY_SIZE(m_spheres); i++) {
                if (m_spheres[i].m_isMovingForwards) {
                    BlendVectors(&ends[i], m_spheres[i].m_from, m_spheres[i].m_to, fraction);
                }
            }
        }
        IThink_FI_CarMatrix ownMatrix = m_matrix;
        GameObject* object = GetCarObject(this);
        Vector3 position(ownMatrix.m_pos);
        for (int k = 0; k < FI_MAX_RACERS; k++) {
            GameObject* other = director->GetRacer(k);
            if (other != 0 && other != object && other->GetType() == GOT_FI_CAR) {
                IThink_FI_Car* car = static_cast<IThink_FI_Car*>(other->m_think);
                IThink_FI_CarMatrix otherMatrix = car->m_matrix;
                Vector3 otherPosition(otherMatrix.m_pos);
                if (Length(otherPosition - position) < 2.5f * m_halfLength) {
                    if (!m_areSpheresUpdated) {
                        UpdateSpheres(a_time);
                        for (int i = 0; i < ARRAY_SIZE(m_spheres); i++) {
                            if (m_spheres[i].m_isMovingForwards) {
                                ends[i] = m_spheres[i].m_to;
                            }
                        }
                    }
                    otherMatrix = car->m_matrix;
                    for (j = 0; j < ARRAY_SIZE(m_spheres); j++) {
                        FI_CarSphere& otherSphere = car->m_spheres[j];
                        Vector3 center = otherSphere.m_offset;
                        TransformPoint(&center, otherMatrix);
                        for (int i = 0; i < ARRAY_SIZE(m_spheres); i++) {
                            FI_CarSphere& sphere = m_spheres[i];
                            if (sphere.m_isMovingForwards) {
                                ends[i].y = center.y;
                                sphere.m_from.y = center.y;
                                float time;
                                Vector3 hitPoint;
                                if (SweepSphereSphere(VEC(&sphere.m_from), VEC(&ends[i]), VEC(&center), VEC(&center),
                                                      &time, VEC(&hitPoint), sphere.m_radius, otherSphere.m_radius)) {
                                    float contactTime = time * a_time;
                                    if (contactTime < hitTime) {
                                        m_motion.m_carSphere = i;
                                        m_motion.m_hitRacer = k;
                                        hitTime = contactTime;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return hitTime;
}

// 0x80203C28
void IThink_FI_Car::SpinFromPush(Vector3* a_point, Vector3* a_push)
{
    float length = Length(*a_push);
    float speed = length;
    if (length < 0.000001f) {
        speed = 0.000001f;
    }
    Vector3 direction;
    ScaleVector(&direction, *a_push, 1.0f / speed);
    IThink_FI_CarMatrix matrix = m_matrix;
    Vector3 side = Cross(direction, Vector3(0.0f, 1.0f, 0.0f));
    Vector3 offset(matrix.m_pos);
    offset -= *a_point;
    float reach = fabsf(Dot(side, offset));
    float arm = reach;
    if (reach < 0.5f) {
        arm = 0.5f;
    }
    float spin = speed / (2.0f * arm);
    ClearPosition(&matrix);
    MatrixInvert(&matrix.rw);
    TransformPoint(&direction, matrix);
    Vector3 ahead(0.0f, 0.0f, 1.0f);
    Vector3 behind(0.0f, 0.0f, -1.0f);
    if (Dot(direction, ahead) < Dot(direction, behind)) {
        if (direction.x < 0.0f) {
            spin *= -1.0f;
        }
    } else if (direction.x > 0.0f) {
        spin *= -1.0f;
    }
    m_motion.m_spinSpeed = spin;
}

static inline void MakeRotationY(IThink_FI_CarMatrix* matrix, float angle)
{
    SetCarIdentity(matrix);
    float sine = sinf(angle);
    float cosine = cosf(angle);
    matrix->m_right.x = cosine;
    matrix->m_right.z = -sine;
    matrix->m_at.x = sine;
    matrix->m_at.z = cosine;
}

// 0x80203F68
void IThink_FI_Car::Move(float a_dt)
{
    if (a_dt < 0.000001f) {
        return;
    }
    GameObject* object = GetPlayerObject();
    IThink_FI_CarMatrix rotation;
    MakeRotationY(&rotation, a_dt * (m_motion.m_turnSpeed * m_velocityTurnRatio));
    TransformPoint(&m_motion.m_velocity, rotation);
    m_areSpheresUpdated = false;
    float hitTime = FindWallHit(a_dt);
    FindCarHit(hitTime, a_dt);
    if (m_motion.m_carSphere >= 0) {
        m_motion.m_wallSphere = -1;
    }
    IThink_FI_CarMatrix next = m_matrix;
    Vector3 middle(next.m_pos);
    middle += m_motion.m_velocity * hitTime;
    TurnAboutUp(&next, m_motion.m_turnSpeed * hitTime);
    // It turns round a point m_pivotOffset along from its middle
    Vector3 before(m_matrix.m_at);
    before *= m_pivotOffset;
    Vector3 after(next.m_at);
    after *= m_pivotOffset;
    after -= before;
    middle -= after;
    next.m_pos.x = middle.x;
    next.m_pos.y = middle.y;
    next.m_pos.z = middle.z;
    TurnAboutUp(&next, m_motion.m_spinSpeed * hitTime);
    m_matrix = next;
    bool correct = true;
    if (m_motion.m_carSphere >= 0) {
        hitTime = 0.0f;
        GameObject* race = GetObject(m_manager);
        if (race != 0 && race->GetType() == GOT_FI_MANAGER) {
            GameObject* other =
                static_cast<IThink_FI_Manager*>(race->m_think)->GetRacer(m_motion.m_hitRacer);
            if (other != 0) {
                IThink_FI_Car* car = static_cast<IThink_FI_Car*>(other->m_think);
                Vector3 position(m_matrix.m_pos);
                Vector3 otherPosition(car->m_matrix.m_pos);
                if (m_isHeavy != 0) {
                    Vector3 push;
                    SetDifference(push, otherPosition, position);
                    MakeUnitVector(&push);
                    push *= m_heavyPush;
                    car->m_motion.m_velocity =
                        m_spheres[m_motion.m_carSphere].m_to - m_spheres[m_motion.m_carSphere].m_from;
                    car->m_motion.m_velocity *= 1.0f / a_dt;
                    car->m_motion.m_velocity += push;
                    MakeUnitVector(&push);
                    push *= -1.0f;
                    m_motion.m_velocity += push;
                } else if (car->m_isHeavy != 0) {
                    m_motion.m_wallNormal = position - otherPosition;
                    MakeUnitVector(&m_motion.m_wallNormal);
                    correct = false;
                    m_motion.m_wallSphere = m_motion.m_carSphere;
                    Vector3 back(m_motion.m_wallNormal);
                    back *= -1.0f;
                    car->m_motion.m_velocity += back;
                } else {
                    float share = m_carBounce;
                    Vector3 away;
                    SetDifference(away, position, otherPosition);
                    MakeUnitVector(&away);
                    Vector3 otherChange = m_motion.m_velocity - car->m_motion.m_velocity;
                    otherChange *= share;
                    Vector3 ownChange = car->m_motion.m_velocity - m_motion.m_velocity;
                    ownChange *= share;
                    m_motion.m_velocity += ownChange;
                    car->m_motion.m_velocity += otherChange;
                    float fraction = hitTime / a_dt;
                    Vector3 point;
                    //! @bug: m_wallSphere was set to -1 above, so this reads m_spheres[-1] (part of
                    //! m_matrix): the point is made of the car's forward axis, not the place where
                    //! the cars touch (m_carSphere). Both cars spin by about the wrong point. Not part of
                    //! FIX_BUGS, as bumps then turn the cars far more.
#if FLOOR_IT_SPIN_FIX
                    point = m_spheres[m_motion.m_carSphere].m_to * fraction;
                    point += m_spheres[m_motion.m_carSphere].m_from * (1.0f - fraction);
#elif AVOID_UB
                    // what the game gets: hitTime is 0 here, so only m_from counts, and that of
                    // m_spheres[-1] is m_matrix.m_at
                    point = Vector3(m_matrix.m_at);
#else
                    point = m_spheres[m_motion.m_wallSphere].m_to * fraction;
                    point += m_spheres[m_motion.m_wallSphere].m_from * (1.0f - fraction);
#endif
                    Vector3 push = ownChange * m_carSpin;
                    SpinFromPush(&point, &push);
                    push = otherChange * 1.0f;
                    car->SpinFromPush(&point, &push);
                    away *= m_carPush;
                    m_motion.m_velocity += away;
                    car->m_motion.m_velocity -= away;
                    CallScriptWithObject("OnCarHit", other, Length(otherChange));
                    car->CallScriptWithObject("OnCarHit", object, Length(ownChange));
                }
            }
        }
    }
    if (m_motion.m_wallSphere >= 0) {
        float bounce = m_wallBounce;
        m_motion.m_velocity = m_spheres[m_motion.m_wallSphere].m_to - m_spheres[m_motion.m_wallSphere].m_from;
        m_motion.m_velocity *= 1.0f / a_dt;
        float length = Length(m_motion.m_velocity);
        float speed = length;
        if (length < 0.01f) {
            speed = 0.01f;
        }
        m_motion.m_velocity *= 1.0f / speed;
        float into = Dot(m_motion.m_velocity, m_motion.m_wallNormal);
        Vector3 along(m_motion.m_wallNormal);
        along *= 2.0f * into;
        m_motion.m_velocity -= along;
        m_motion.m_velocity *= speed;
        CallScriptWithFloat("OnWallHit", speed * (-1.0f * into));
        float loss = (-1.0f * into) * (1.0f - bounce);
        float before = Length(m_motion.m_velocity);
        m_motion.m_velocity -= m_motion.m_velocity * loss;
        if (correct) {
            float fraction = hitTime / a_dt;
            Vector3 point;
            point = m_spheres[m_motion.m_wallSphere].m_to * fraction;
            point += m_spheres[m_motion.m_wallSphere].m_from * (1.0f - fraction);
            float lost = before - Length(m_motion.m_velocity);
            Vector3 push = m_motion.m_wallNormal * (lost * m_wallSpin);
            SpinFromPush(&point, &push);
        }
        m_motion.m_velocity += m_motion.m_wallNormal * m_wallPush;
    }
    object->m_collide->Move(&m_matrix.rw, false, false);
}

static inline Vector3 Turned(Vector3 point, const IThink_FI_CarMatrix& matrix) {
    TransformPoint(&point, matrix);
    return point;
}
static inline void MakeRotationX(IThink_FI_CarMatrix* matrix, float angle) {
    SetCarIdentity(matrix);
    float sine = sin(angle);
    float cosine = cos(angle);
    matrix->m_up.y = cosine;
    matrix->m_up.z = sine;
    matrix->m_at.z = cosine;
    matrix->m_at.y = -sine;
}
static inline float Difference(float from, float other) {
    return from - other;
}

// 0x80205354
void IThink_FI_Car::UpdateBody(float a_dt)
{
    GameObject* object = GetPlayerObject();
    IThink_FI_CarMatrix matrix = m_matrix;
    IThink_FI_CarMatrix rotation = matrix;
    ClearPosition(&rotation);
    MatrixInvert(&rotation.rw);
    Vector3 localVelocity = Turned(m_motion.m_velocity, rotation);
    float roll;
    float rate1 = m_bobRate1;
    float rate2 = m_bobRate2;
    if (m_engine.m_isOffRoad || m_engine.m_isOnRippleStrip) {
        rate1 *= m_motion.m_offRoadBobScale;
        rate2 *= m_motion.m_offRoadBobScale;
    }
    m_motion.m_bobPhase1 = a_dt * (localVelocity.z * rate1) + m_motion.m_bobPhase1;
    m_motion.m_bobPhase1 = fmod(m_motion.m_bobPhase1, 6.3f);
    m_motion.m_bobPhase2 = a_dt * (localVelocity.z * rate2) + m_motion.m_bobPhase2;
    m_motion.m_bobPhase2 = fmod(m_motion.m_bobPhase2, 6.3f);
    float pitch = m_bobSize * Difference(cos(m_motion.m_bobPhase1), cos(m_motion.m_bobPhase2));
    MakeRotationX(&rotation, pitch);
    MatrixPrepend(&matrix.rw, &rotation.rw);
    roll = m_rollPerSideSpeed * localVelocity.x;
    MakeRotationZ(&rotation, roll);
    MatrixPrepend(&matrix.rw, &rotation.rw);
    Vector3 side(m_width, 0.0f, 0.0f);
    TransformPoint(&side, rotation);
    Vector3 position(matrix.m_pos);
    position.y += fabsf(side.y);
    matrix.m_pos.x = position.x;
    matrix.m_pos.y = position.y;
    matrix.m_pos.z = position.z;
    matrix.m_flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(object->m_frame, &matrix.rw, 0);
}

// 0x802056F0
void IThink_FI_Car::UpdateShadow()
{
    GameObject* shadow = GetObject(m_engine.m_shadow);
    if (shadow != 0) {
        IThink_FI_CarMatrix matrix = m_matrix;
        Vector3 position = Vector3(matrix.m_pos);
        position -= Scaled(matrix.m_at, m_centerOffset);
        ZoneCollisionWorld* world = GetCollisionWorld(GetPlayerObject());
        if (world != 0) {
            Vector3 top = position;
            Vector3 bottom = position;
            top.y += 1.0f;
            bottom.y -= 1.0f;
            CollisionHit hit;
            if (world->CastSegment(&top, &bottom, &hit, GROUP_OBJECT | GROUP_PLAYER,
                                   (unsigned int)GetPlayerObject()->m_zones[0])) {
                position = hit.m_point;
                position += hit.m_normal * 0.02f;
            } else {
                hit.m_object = 0;
                position = bottom;
            }
            bool wasOffRoad = m_engine.m_isOffRoad;
            m_engine.m_isOffRoad = false;
            bool wasOnRipple = m_engine.m_isOnRippleStrip;
            m_engine.m_isOnRippleStrip = false;
            if (hit.m_object != 0) {
                CollisionPolygon polygon;
                if (hit.m_object->GetPolygon(hit.m_triangle, &polygon)) {
                    CollisionMaterial* material =
                        world->FindMaterial(polygon.m_material);
                    if (material != 0) {
                        if (material->m_friction < 0.5f) {
                            m_engine.m_isOffRoad = true;
                        } else if (material->m_friction > 1.5f) {
                            m_engine.m_isOnRippleStrip = true;
                        }
                    }
                }
            }
            if (wasOffRoad) {
                if (!m_engine.m_isOffRoad) {
                    CallScript("OnCarOnRoad");
                }
            } else if (m_engine.m_isOffRoad) {
                CallScript("OnCarOffRoad");
            }
            if (wasOnRipple) {
                if (!m_engine.m_isOnRippleStrip) {
                    CallScript("OnCarOffRipple");
                }
            } else if (m_engine.m_isOnRippleStrip) {
                CallScript("OnCarOnRipple");
            }
        }
        matrix.m_pos.x = position.x;
        matrix.m_pos.y = position.y;
        matrix.m_pos.z = position.z;
        matrix.m_flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(shadow->m_frame, &matrix.rw, 0);
    } else {
        GameObject* newShadow = GetPlayerObject()->m_world->CreateObject(
            m_engine.m_shadowTemplateName, 0, GetPlayerObject()->m_zones[0]->m_data->m_name, false);
        m_engine.m_shadow = newShadow;
    }
}

inline void IThink_FI_Car::UpdateSteering(float a_dt)
{
    if (fabsf(m_motion.m_steering - m_motion.m_targetSteering) > 0.000001f) {
        if (m_motion.m_steering < m_motion.m_targetSteering) {
            m_motion.m_steering += m_steerSpeed * a_dt;
            if (m_motion.m_steering > m_motion.m_targetSteering) {
                m_motion.m_steering = m_motion.m_targetSteering;
            }
        } else {
            m_motion.m_steering -= m_steerSpeed * a_dt;
            if (m_motion.m_steering < m_motion.m_targetSteering) {
                m_motion.m_steering = m_motion.m_targetSteering;
            }
        }
    }
}

// 0x80205A6C
void IThink_FI_Car::Drive(float a_dt)
{
    m_motion.m_turnSpeed = 0.0f;
    bool wasBraking = m_motion.m_isBraking;
    m_motion.m_isBraking = false;
    if (m_motion.m_boostTime > 0.0f) {
        m_motion.m_boostTime -= a_dt;
        if (m_motion.m_boostTime <= 0.0f) {
            CallScript("OnBoostEnd");
        }
        Vector3 forward(m_matrix.m_at);
        m_motion.m_velocity += forward * a_dt * m_boostAcceleration;
    }
    if (m_motion.m_powerSlideTime > 0.0f) {
        m_motion.m_powerSlideTime -= a_dt;
        if (m_motion.m_powerSlideTime <= 0.0f) {
            m_motion.m_powerSlideTime = 0.0f;
            CallScript("OnPowerSlideEnd");
        }
    }
    if (m_padIndex >= 0) {
        Viewport* viewport = ViewportAt(m_viewIndex);
        if (viewport != 0) {
            viewport->GetCamera();  // the result isn't used
        }
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0) {
            float stick = pad->GetAxis(0) / 127.0f;
            pad->GetAxis(1);
            IThink_FI_CarMatrix matrix = m_matrix;
            Vector3 forward(matrix.m_at);
            float grip = 0.0f;
            if ((pad->IsHeld(FI_ACTION_ACCELERATE) || m_motion.m_boostTime > 0.0f) && m_motion.m_isThrottleEnabled) {
                m_motion.m_velocity += forward * a_dt * m_acceleration;
                grip = m_throttleGrip;
                m_engine.m_isThrottleOpen = true;
            }
            if (pad->IsHeld(FI_ACTION_BRAKE) || pad->IsHeld(FI_ACTION_BRAKE_ALT)) {
                m_motion.m_velocity -= forward * a_dt * m_brakeDeceleration;
                if (m_motion.m_powerSlideTime < 0.000001f) {
                    //! @bug: the car script's handler is named OnPowerSlideBegin, so it never runs: there's no
                    //! voice line when a power slide starts.
#if FIX_BUGS
                    CallScript("OnPowerSlideBegin");
#else
                    CallScript("OnPowerSlideStart");
#endif
                }
                m_motion.m_powerSlideTime = m_powerSlideDuration;
                m_motion.m_isBraking = true;
            }
            grip += fabsf(m_motion.m_forwardSpeed) / m_fullGripSpeed;
            if (m_motion.m_powerSlideTime > 0.0f) {
                float speed = Length(m_motion.m_velocity);
                if (speed > 0.000001f) {
                    float fraction = fabsf(m_motion.m_forwardSpeed / speed);
                    if (fraction > 1.0f) {
                        fraction = 1.0f;
                    }
                    float slide = 1.0f - fraction;
                    slide *= m_slideSpin;
                    m_motion.m_spinSpeed -= stick * slide;
                }
            }
            if (grip > 1.0f) {
                grip = 1.0f;
            }
            m_motion.m_targetSteering = -stick * m_maxTurnSpeed;
            UpdateSteering(a_dt);
            m_motion.m_turnSpeed = m_motion.m_steering * grip;
            if (fabsf(m_motion.m_turnSpeed) > 0.000001f && m_motion.m_forwardSpeed < -0.000001f) {
                m_motion.m_turnSpeed *= -1.0f;
            }
        }
    } else {
        DriveComputer(a_dt);
    }
    if (m_motion.m_isBraking) {
        if (!wasBraking) {
            CallScript("OnBrakesOn");
        }
    } else if (wasBraking) {
        CallScript("OnBrakesOff");
    }
}

// 0x802060E8
void IThink_FI_Car::Coast(float a_dt)
{
    float grip = fabsf(m_motion.m_forwardSpeed) / m_fullGripSpeed;
    if (grip > 1.0f) {
        grip = 1.0f;
    }
    m_motion.m_targetSteering = 0.0f;
    UpdateSteering(a_dt);
    m_motion.m_turnSpeed = m_motion.m_steering * grip;
}

// 0x80206190
// Follows the track, passes the cars ahead, and turns back if it faces the wrong way
void IThink_FI_Car::DriveComputer(float a_dt)
{
    GameObject* object = GetPlayerObject();
    GameObject* race = GetObject(m_manager);
    if (race != 0 && race->GetType() == GOT_FI_MANAGER) {
        IThink_FI_CarMatrix matrix = m_matrix;
        Vector3 forward(matrix.m_at);
        IThink_FI_Manager* director = static_cast<IThink_FI_Manager*>(race->m_think);
        Vector3 direction;
        float lineOffset;
        if (!director->GetSteering(object, &direction, &lineOffset)) {
            return;
        }
        float throttle = GetCurveValue(FI_CURVE_BOT_SPEED, false, m_difficulty);
        if (!m_motion.m_isThrottleEnabled) {
            throttle = 0.0f;
        }
        m_motion.m_velocity += forward * (m_engine.m_aiSkill * (m_acceleration * (throttle * a_dt)));
        m_engine.m_isThrottleOpen = true;
        float grip = m_throttleGrip;
        grip += fabsf(m_motion.m_forwardSpeed) / m_fullGripSpeed;
        if (grip > 1.0f) {
            grip = 1.0f;
        }
        float facing = Dot(forward, direction);
        if (facing < 0.0f) {
            // it's the wrong way round: turn towards the side with more room
            float rightRoom = 1.0f;
            float leftRoom = rightRoom;
            ZoneCollisionWorld* world = object->m_world->m_collisionWorld;
            if (world != 0) {
                Vector3 from(matrix.m_pos);
                from.y += 1.0f;
                Vector3 beside = Cross(Vector3(0.0f, 1.0f, 0.0f), direction);
                float reach = 10.0f;
                Vector3 across;
                across.z = beside.z * reach;
                across.y = beside.y * reach;
                across.x = beside.x * reach;
                Vector3 to = from + across;
                CollisionHit hit;
                if (world->CastSegment(&from, &to, &hit, GROUP_OBJECT | GROUP_PLAYER,
                                       (unsigned int)GetPlayerObject()->m_zones[0])) {
                    rightRoom = hit.m_fraction;
                }
                to = from - across;
                if (world->CastSegment(&from, &to, &hit, GROUP_OBJECT | GROUP_PLAYER,
                                       (unsigned int)GetPlayerObject()->m_zones[0])) {
                    leftRoom = hit.m_fraction;
                }
            }
            float turnSide = 1.0f;
            if (rightRoom > leftRoom) {
                turnSide = -1.0f;
            }
            m_motion.m_turnSpeed = grip * (turnSide * m_maxTurnSpeed);
        } else {
            IThink_FI_CarMatrix inverse = matrix;
            MatrixInvert(&inverse.rw);
            ClearPosition(&inverse);
            Vector3 localDirection = direction;
            TransformPoint(&localDirection, inverse);
            float steering = 2.0f * localDirection.x;
            Vector3 localVelocity = m_motion.m_velocity;
            TransformPoint(&localVelocity, inverse);
            steering -= 0.125f * (facing * (localVelocity.x *
                                            GetCurveValue(FI_CURVE_BOT_OVERSTEER, false, m_difficulty)));
            Vector3 position(matrix.m_pos);
            if (m_steer.m_probeRange > 0.0f) {
                for (int i = 0; i < FI_MAX_RACERS; i++) {
                    GameObject* other = director->GetRacer(i);
                    if (other != 0 && other != object && other->GetType() == GOT_FI_CAR) {
                        IThink_FI_Car* car = static_cast<IThink_FI_Car*>(other->m_think);
                        Vector3 offset(car->m_matrix.m_pos);
                        offset -= position;
                        if (Length(offset) < 1.5f * m_steer.m_probeRange) {
                            TransformPoint(&offset, inverse);
                            if (offset.z > 0.0f && offset.z < m_steer.m_probeRange &&
                                fabsf(offset.x) < 2.5f * m_width) {
                                // pass it on the side with more room
                                float rightRoom = 1.0f;
                                float leftRoom = rightRoom;
                                ZoneCollisionWorld* world = object->m_world->m_collisionWorld;
                                if (world != 0) {
                                    Vector3 from(car->m_matrix.m_pos);
                                    from.y += 1.0f;
                                    Vector3 beside =
                                        Cross(Vector3(0.0f, 1.0f, 0.0f), direction);
                                    float reach = 10.0f;
                                    Vector3 across;
                                    across.z = beside.z * reach;
                                    across.y = beside.y * reach;
                                    across.x = beside.x * reach;
                                    Vector3 to = from + across;
                                    CollisionHit hit;
                                    if (world->CastSegment(&from, &to, &hit, GROUP_OBJECT | GROUP_PLAYER,
                                                           (unsigned int)GetPlayerObject()->m_zones[0])) {
                                        rightRoom = hit.m_fraction;
                                    }
                                    to = from - across;
                                    if (world->CastSegment(&from, &to, &hit, GROUP_OBJECT | GROUP_PLAYER,
                                                           (unsigned int)GetPlayerObject()->m_zones[0])) {
                                        leftRoom = hit.m_fraction;
                                    }
                                }
                                if (rightRoom > leftRoom) {
                                    lineOffset = 2.5f * m_width;
                                } else {
                                    lineOffset = -2.5f * m_width;
                                }
                            }
                        }
                    }
                }
            }
            steering += lineOffset * facing;
            if (steering > 1.0f) {
                steering = 1.0f;
            } else if (steering < -1.0f) {
                steering = -1.0f;
            }
            m_motion.m_targetSteering = steering * m_maxTurnSpeed;
            UpdateSteering(a_dt);
            m_motion.m_turnSpeed = m_motion.m_steering * grip;
        }
    }
}

// 0x80206A18
void IThink_FI_Car::CallScript(const char* a_name)
{
    GameObject* object = GetPlayerObject();
    IScript* script = object->m_script;
    if (script != 0 &&
        gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
        gmCallScript::Thread()->m_user = (int)GetPlayerObject();
        gmCallScript::End();
    }
}

// 0x80206C48
void IThink_FI_Car::CallScriptWithFloat(const char* a_name, float a_value)
{
    GameObject* object = GetPlayerObject();
    IScript* script = object->m_script;
    if (script != 0 &&
        gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
        gmCallScript::Thread()->m_user = (int)GetPlayerObject();
        gmCallScript::AddParamFloat(a_value);
        gmCallScript::End();
    }
}

// 0x80206EC0
void IThink_FI_Car::CallScriptWithObject(const char* a_name, GameObject* a_other, float a_value)
{
    IScript* otherScript = a_other->m_script;
    GameObject* object = GetPlayerObject();
    IScript* script = object->m_script;
    if (script != 0 &&
        gmCallScript::BeginObject(a_name, &script->m_table, script->GetUserObject(), true)) {
        gmCallScript::Thread()->m_user = (int)GetPlayerObject();
        if (otherScript != 0) {
            gmCallScript::AddParamUser(otherScript->GetUserObject());
        } else {
            gmCallScript::AddParamNull();
        }
        gmCallScript::AddParamFloat(a_value);
        gmCallScript::End();
    }
}

// The script functions, named after their script names (real); the gmf prefix is made up

// 0x802071C8
// FI_Car_SetScriptedState(state)
int gmfFI_Car_SetScriptedState(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(state, 0);
    IThink_FI_Car* car = GetThisCar(a_thread);
    if (car == 0) {
        return GM_EXCEPTION;
    }
    if (state != 0) {
        if (car->m_scriptedState != 1) {
            car->m_scriptedState = 1;
        }
    } else if (car->m_scriptedState != 0) {
        car->m_scriptedState = 0;
    }
    return GM_OK;
}

// 0x802072C4
// FI_Car_SetGooFlag(inGoo): counts the goo puddles it's in. A leftover: the puddle script's calls
// are commented out (it spins the car with FI_Car_SpinCarDynamics instead)
int gmfFI_Car_SetGooFlag(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(inGoo, 0);
    IThink_FI_Car* car = GetThisCar(a_thread);
    if (car == 0) {
        return GM_EXCEPTION;
    }
    if (inGoo != 0) {
        car->m_engine.m_gooCount++;
    } else {
        car->m_engine.m_gooCount--;
        if (car->m_engine.m_gooCount < 0) {
            car->m_engine.m_gooCount = 0;
        }
    }
    return GM_OK;
}

// 0x802073C4
// FI_Car_ActivateBoost([acceleration, duration]): the car's data gives the defaults
int gmfFI_Car_ActivateBoost(gmThread* a_thread)
{
    IThink_FI_Car* car = GetThisCar(a_thread);
    if (car == 0) {
        return GM_EXCEPTION;
    }
    float acceleration = a_thread->ParamFloat(0, car->m_defaultBoostAcceleration);
    float duration = a_thread->ParamFloat(1, car->m_defaultBoostDuration);
    car->m_boostAcceleration = acceleration;
    car->m_boostDuration = duration;
    car->m_motion.m_boostTime = car->m_boostDuration;
    car->CallScript("OnBoostStart");
    return GM_OK;
}

// 0x8020753C
// FI_Car_GetForwardSpeed()
int gmfFI_Car_GetForwardSpeed(gmThread* a_thread)
{
    IThink_FI_Car* car = GetThisCar(a_thread);
    if (car == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(car->m_motion.m_forwardSpeed);
    return GM_OK;
}

// 0x80207608
// FI_Car_GetSideSpeed()
int gmfFI_Car_GetSideSpeed(gmThread* a_thread)
{
    IThink_FI_Car* car = GetThisCar(a_thread);
    if (car == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(car->m_motion.m_sideSpeed);
    return GM_OK;
}

// 0x802076D4
// FI_Car_GetSpinSpeed(), in degrees
int gmfFI_Car_GetSpinSpeed(gmThread* a_thread)
{
    IThink_FI_Car* car = GetThisCar(a_thread);
    if (car == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(57.295776f * car->m_motion.m_spinSpeed);
    return GM_OK;
}

// 0x802077A8
// FI_Car_SpinCarDynamics(degrees, time)
int gmfFI_Car_SpinCarDynamics(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_FLOAT_PARAM(spin, 0);
    GM_CHECK_FLOAT_PARAM(time, 1);
    IThink_FI_Car* car = GetThisCar(a_thread);
    if (car == 0) {
        return GM_EXCEPTION;
    }
    if (car->m_motion.m_steering + RandRange(-0.05f, 0.05f) < 0.0f) {
        spin *= -1.0f;
    }
    car->m_motion.m_forcedSpin = 0.017453292f * spin / time;
    car->m_motion.m_forcedSpinTime = time;
    return GM_OK;
}

// 0x80207978
// FI_Car_EnableThrottle(on): a leftover, the script's calls are commented out
int gmfFI_Car_EnableThrottle(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    IThink_FI_Car* car = GetThisCar(a_thread);
    if (car == 0) {
        return GM_EXCEPTION;
    }
    car->m_motion.m_isThrottleEnabled = on == 1;
    return GM_OK;
}

// 0x80207A50
// FI_Car_SetAISkill(skill): a leftover, no script calls it
int gmfFI_Car_SetAISkill(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(skill, 0);
    IThink_FI_Car* car = GetThisCar(a_thread);
    if (car == 0) {
        return GM_EXCEPTION;
    }
    car->m_engine.m_aiSkill = skill;
    return GM_OK;
}

static gmFunctionEntry s_FI_CarLib[] = {
    {"FI_Car_SetScriptedState", gmfFI_Car_SetScriptedState},
    {"FI_Car_SetGooFlag", gmfFI_Car_SetGooFlag},
    {"FI_Car_ActivateBoost", gmfFI_Car_ActivateBoost},
    {"FI_Car_GetForwardSpeed", gmfFI_Car_GetForwardSpeed},
    {"FI_Car_GetSideSpeed", gmfFI_Car_GetSideSpeed},
    {"FI_Car_GetSpinSpeed", gmfFI_Car_GetSpinSpeed},
    {"FI_Car_SpinCarDynamics", gmfFI_Car_SpinCarDynamics},
    {"FI_Car_EnableThrottle", gmfFI_Car_EnableThrottle},
    {"FI_Car_SetAISkill", gmfFI_Car_SetAISkill},
};

// 0x80207B5C
void BindFICarLib(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_FI_CarLib, ARRAY_SIZE(s_FI_CarLib));
}

// 0x80207B8C
FI_CarSphere::FI_CarSphere()
{
    m_offset.x = 0.0f;
    m_offset.y = 0.0f;
    m_offset.z = 0.0f;
    m_from.x = 0.0f;
    m_from.y = 0.0f;
    m_from.z = 0.0f;
    m_to.x = 0.0f;
    m_to.y = 0.0f;
    m_to.z = 0.0f;
    m_radius = 1.0f;
    m_isMovingForwards = false;
}

// 0x80207BC8
AnimControllerEntry* IThink_FI_Car::GetAnimations(int* a_count)
{
    *a_count = ARRAY_SIZE(m_anims);
    return m_anims;
}
