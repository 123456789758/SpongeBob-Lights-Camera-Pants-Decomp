// The file name is made up (the original's isn't known).
// IThink_Patrol, the goalie's behaviour part: it stands, or walks from waypoint to waypoint of a
// named grid, casts beams to steer round walls, and picks its animation from its speed.
// The property, state and animation names are real; the other names are made up.
#include "game/players/IThink_Patrol.h"
#include "game/objects/Wind.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/physics/CollisionWorld.h"
#include "engine/objects/parts/Module.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/world/WaypointGraph.h"
#include "engine/world/World.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/memory/EngineHeap.h"
#include "engine/util/Construct.h"
#include "engine/macros.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <new>

int stricmp(const char* a, const char* b);

inline Vector3::Vector3() {}

// Zero stays zero
static inline void SetUnitVector(Vector3& a_out, const Vector3& a_vector) {
    float length = sqrtf(a_vector.LengthSquared());
    if (length == 0.0f) {
        a_out.x = a_out.y = a_out.z = 0.0f;
    } else {
        float scale = 1.0f / length;
        a_out.x = a_vector.x * scale;
        a_out.y = a_vector.y * scale;
        a_out.z = a_vector.z * scale;
    }
}

static inline void CopyV3d(Vector3* a_out, const RwV3d* a_value) {
    a_out->x = a_value->x;
    a_out->y = a_value->y;
    a_out->z = a_value->z;
}

static inline void CopyWaypoint(Vector3* a_out, const Waypoint& a_point) {
    a_out->x = a_point.x;
    a_out->y = a_point.y;
    a_out->z = a_point.z;
}

static inline void GoToWaypoint(IThink_Patrol* a_part, WaypointGraph* a_grid, unsigned int a_next,
                                IMoveBiPed* a_mover) {
    if (a_next != -1) {
        CopyWaypoint(&a_part->m_target, a_grid->m_points[a_next]);
        a_part->m_waypoint = a_next;
        a_mover->SetTarget(&a_part->m_target);
        a_mover->SetFlags(MOVE_STATE_TO_TARGET);
    }
}

// 0x800BCC78
PatrolDirection::PatrolDirection() {
}

// The next three only make the constructor match; their form is a guess
static inline Vector3 DirectionAt(float a_angle) {
    float dirX = sinf(a_angle);
    float dirZ = cosf(a_angle);
    Vector3 dir(dirX, 0.0f, dirZ);
    return dir;
}

static inline void SetNameCallback(AnimController& a_blender, void (*a_callback)(void*), void* a_data) {
    a_blender.m_owner = static_cast<AnimControllerOwner*>(a_data);
    a_blender.m_setupCallback = a_callback;
}

inline void IThink_Patrol::LayOutDirections() {
    float angle = 0.0f;
    for (int i = 0; i < ARRAY_SIZE(m_directions); i++) {
        Vector3 dir = DirectionAt(angle);
        m_directions[i].SetDirection(dir);
        angle += 0.3926991f;
    }
}

IThink_Patrol::IThink_Patrol()
    : IThink(0, UPDATE_IN_SHOWN_ZONE, 0), m_waypoint(-1), m_isTurnedAway(false), m_avoidRange(-1.0f),
      m_beamRadius(0.0f), m_isSteering(false) {
    m_animController.SetBlendTimes(0.25f, 0.25f);
    SetNameCallback(m_animController, NameAnimations, this);
    for (int i = 0; i < ARRAY_SIZE(m_anims); i++) {
        m_animController.AddEntry(&m_anims[i]);
    }
    m_animController.Reset();
    LayOutDirections();
}

// 0x800BCC7C
IThink_Patrol::~IThink_Patrol() {
}

// 0x800BCD0C
// It starts patrolling if the data names a grid that exists
IThink* CreateIThink_Patrol(GameObject* a_object, ObjectData* a_data) {
    PatrolData* patrolData = static_cast<PatrolData*>(a_data);
    IThink_Patrol* part = (IThink_Patrol*)MemAlloc(sizeof(IThink_Patrol), 0);
    ConstructAt(part);
    part->SetOwner(a_object);
    part->m_state = IThink_Patrol::STATE_NORMAL;
    CopyV3d(&part->m_target, &a_object->m_frame->modelling.pos);
    if (patrolData->m_gridName != 0 && *patrolData->m_gridName != 0) {
        strcpy(part->m_gridName.m_chars, patrolData->m_gridName);
        if (a_object->m_world->m_waypoints != 0) {
            unsigned int idx = a_object->m_world->m_waypoints->FindWaypoint(patrolData->m_gridName);
            if (idx != -1) {
                CopyWaypoint(&part->m_target, a_object->m_world->m_waypoints->m_points[(unsigned short)idx]);
                part->m_state = IThink_Patrol::STATE_PATROL;
                IMoveBiPed* mover = static_cast<IMoveBiPed*>(a_object->m_move);
                part->m_waypoint = idx;
                if (mover != 0) {
                    mover->SetTarget(&part->m_target);
                    mover->SetFlags(MOVE_STATE_TO_TARGET);
                }
            }
        }
    }
    part->m_avoidRange = patrolData->m_avoidRange;
    part->m_beamRadius = patrolData->m_beamRadius;
    return part;
}

// 0x800BCE68
void IThink_Patrol::Release() {
    this->~IThink_Patrol();
    MemFree(this);
}

// 0x800BCEAC
void IThink_Patrol::Update(float a_dt) {
    if (m_state != STATE_PATROL) {
        AvoidAhead();
    } else {
        UpdatePatrol();
    }
}

// 0x800BCEE0
// Gives the animation part the controller
bool IThink_Patrol::Activate() {
    GameObject* object = IComponent::m_owner;
    if (object->m_animate != 0) {
        object->m_animate->m_controller = &m_animController;
    }
    return true;
}

// 0x800BCF00
void IThink_Patrol::Deactivate() {
}

// 0x800BCF04
// SetState (Normal or Patrol), SetPatrolGrid, SetAvoidanceRange, SetAvoidanceBeamRadius
int IThink_Patrol::SetProperty(const char* a_name, const char* a_value) {
    if (stricmp(a_name, "SetState") == 0) {
        if (stricmp(a_value, "Normal") == 0) {
            SetState(STATE_NORMAL);
            return 1;
        }
        if (stricmp(a_value, "Patrol") == 0) {
            SetState(STATE_PATROL);
            return 1;
        }
    } else if (stricmp(a_name, "SetPatrolGrid") == 0) {
        if (stricmp(m_gridName.m_chars, a_value) == 0) {
            return 1;
        }
        strcpy(m_gridName.m_chars, a_value);
        WaypointGraph* grid = IComponent::m_owner->m_world->m_waypoints;
        if (grid != 0) {
            unsigned int idx = grid->FindWaypoint(a_value);
            if (idx != -1) {
                CopyWaypoint(&m_target, grid->m_points[(unsigned short)idx]);
                IMoveBiPed* mover = static_cast<IMoveBiPed*>(IComponent::m_owner->m_move);
                m_waypoint = idx;
                if (m_state == STATE_PATROL && mover != 0) {
                    mover->SetTarget(&m_target);
                    mover->SetFlags(MOVE_STATE_TO_TARGET);
                }
                return 1;
            }
        }
        return 0;
    } else if (stricmp(a_name, "SetAvoidanceRange") == 0) {
        m_avoidRange = atof(a_value);
        return 1;
    } else if (stricmp(a_name, "SetAvoidanceBeamRadius") == 0) {
        m_beamRadius = atof(a_value);
        if (m_beamRadius < 0.0f) {
            m_beamRadius = 0.0f;
        }
        return 1;
    }
    return 0;
}

// 0x800BD134
// Starting to patrol sends it to its target
void IThink_Patrol::SetState(int a_state) {
    if (a_state != m_state) {
        switch (a_state) {
        case STATE_NORMAL:
            break;
        case STATE_PATROL: {
            IMoveBiPed* mover = static_cast<IMoveBiPed*>(IComponent::m_owner->m_move);
            if (mover != 0) {
                mover->SetTarget(&m_target);
                mover->SetFlags(MOVE_STATE_TO_TARGET);
            }
            break;
        }
        }
        m_state = a_state;
    }
}

// ObjectWorld.h's GetCollisionWorld changes the code here
static inline CollisionWorld* CollisionWorldOf(GameObject* a_object) {
    return a_object->m_world->m_collisionWorld;
}

static inline int CollisionMaskOf(const CollisionObject* a_object) {
    return a_object->m_blockMask;
}

// 0x800BD1D0
// Casts a beam towards its target, bouncing it off walls (3 times at most), and sends it the way
// the last bounce goes
void IThink_Patrol::AvoidAhead() {
    UpdateAnimations();
    if (m_avoidRange > 0.0f) {
        IMoveBiPed* mover = static_cast<IMoveBiPed*>(IComponent::m_owner->m_move);
        if (mover != 0 && (mover->GetFlags() & MOVE_STATE_TO_TARGET)) {
            if (m_isTurnedAway) {
                mover->SetTarget(&m_savedTarget);
                m_isTurnedAway = false;
            }
            CollisionWorld* world = CollisionWorldOf(IComponent::m_owner);
            if (world != 0) {
                CollisionHit hit;
                float range = m_avoidRange;
                // Its own collision object is left out while the beam's cast
                CollisionObject* body = IComponent::m_owner->m_collide->m_object;
                int mask = CollisionMaskOf(body);
                body->m_blockMask = 0;
                int bounces = 0;
                Matrix matrix = IComponent::m_owner->m_frame->modelling;
                Vector3 dir(0.0f, 0.0f, 0.0f);  // SetUnitVector below sets all of it
                Vector3 pos(matrix.pos);
                const Vector3* goal = mover->GetTarget();
                Vector3 way(goal->x - pos.x, goal->y - pos.y, goal->z - pos.z);
                SetUnitVector(dir, way);
                Vector3 target;
                bool blocked;
                do {
                    Vector3 from(pos);
                    from.y += 0.3f;
                    Vector3 to(dir);
                    to *= range;
                    to += from;
                    if (m_beamRadius < 0.01f) {
                        blocked = world->CastSegment(&from, &to, &hit, GROUP_OBJECT,
                                                     (unsigned int)IComponent::m_owner->m_zones[0]);
                    } else {
                        Vector3 beamFrom(from);
                        beamFrom.y += m_beamRadius;
                        Vector3 beamTo(to);
                        beamTo.y += m_beamRadius;
                        blocked = world->CastSphere(m_beamRadius, &beamFrom, &beamTo, &hit, GROUP_OBJECT,
                                                    (unsigned int)IComponent::m_owner->m_zones[0]);
                    }
                    if (blocked) {
                        // Only a wall counts, not the floor
                        blocked = false;
                        if (fabsf(hit.m_normal.y) < 0.707f) {
                            blocked = true;
                            bounces++;
                            float along = Dot(dir, hit.m_normal);
                            float twice = 2.0f * along;
                            Vector3 back = hit.m_normal;
                            back *= twice;
                            Vector3 out = dir - back;
                            dir.x = out.x;
                            dir.y = 0.0f;
                            dir.z = out.z;
                            Normalize(dir);
                            out *= range;
                            target = hit.m_point + out;
                            // The next beam starts just off the wall
                            pos = hit.m_normal * (0.05f + m_beamRadius);
                            pos += hit.m_point;
                            pos.y -= 0.3f;
                            hit.m_point -= from;
                            to = dir;
                            to *= 100.0f;
                            target += to;
                        }
                    }
                } while (blocked && bounces < 3);
                IComponent::m_owner->m_collide->m_object->m_blockMask = mask;
                if (bounces != 0) {
                    m_savedTarget = *mover->GetTarget();
                    m_isTurnedAway = true;
                    mover->SetTarget(&target);
                }
            }
        } else {
            m_isTurnedAway = false;
        }
    } else {
        m_isTurnedAway = false;
    }
}

// 0x800BD8E4
// At a waypoint, goes on to a random linked one
void IThink_Patrol::UpdatePatrol() {
    UpdateAnimations();
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(IComponent::m_owner->m_move);
    if (mover != 0) {
        RestoreTarget(mover);
        if (mover->GetFlags() == 0) {
            WaypointGraph* grid = IComponent::m_owner->m_world->m_waypoints;
            if (grid != 0) {
                int links = grid->m_points[(unsigned short)m_waypoint].m_linkCount;
                if (links > 0) {
                    int link = rand() % links;
                    unsigned int first = grid->m_points[(unsigned short)m_waypoint].m_firstLink;
                    GoToWaypoint(this, grid, grid->m_links[link + first], mover);
                }
            }
        }
        SteerAroundWalls(mover);
    }
}

static inline IAnimate* GetAnimate(const GameObject* a_object) {
    return a_object->m_animate;
}

// 0x800BDA38
// Only idles while attached to another object
void IThink_Patrol::UpdateAnimations() {
    GameObject* object = IComponent::m_owner;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    IAnimate* anim = GetAnimate(object);
    if (object->m_hierarchy != 0 && object->m_hierarchy->GetParent() != 0) {
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_IDLE].m_weight = 1.0f;
        m_animController.EndUpdate();
        return;
    }
    if (mover != 0 && anim != 0) {
        m_animController.BeginUpdate(anim);
        Vector3 velocity(*mover->GetActualVelocity());
        velocity.y = 0.0f;
        float speed = sqrtf(velocity.LengthSquared());
        if (mover->GetFlags() & MOVE_STATE_STOP_TO_TURN) {
            m_anims[ANIM_TURN].m_weight = 1.0f;
        } else if (speed < 0.1f * GetAnimMotionSpeed(m_anims[ANIM_WALK])) {
            m_anims[ANIM_IDLE].m_weight = 1.0f;
        } else if (m_animController.BlendBySpeed(speed, &m_anims[ANIM_IDLE], &m_anims[ANIM_WALK])) {
            m_anims[ANIM_IDLE].m_weight = -1.0f;
            m_anims[ANIM_WALK].m_weight = 1.0f;
            anim->SetMotionSpeed(speed, BONE_SET_WALK);
        } else if (!m_animController.BlendBySpeed(speed, &m_anims[ANIM_WALK], &m_anims[ANIM_RUN])) {
            if (m_animController.BlendBySpeed(speed, &m_anims[ANIM_RUN], 0)) {
                anim->SetMotionSpeed(speed, BONE_SET_RUN);
            }
        }
        m_animController.EndUpdate();
    }
}

// 0x800BDCEC
void IThink_Patrol::NameAnimations(void* a_user) {
    IThink_Patrol* part = static_cast<IThink_Patrol*>(a_user);
    part->m_anims[IThink_Patrol::ANIM_IDLE].m_flags = ANIM_CYCLE | ANIM_NO_ROOT_Z;
    part->m_anims[IThink_Patrol::ANIM_IDLE].m_name = "Idle";
    part->m_anims[IThink_Patrol::ANIM_WALK].m_flags = ANIM_CYCLE | ANIM_NO_ROOT_Z;
    part->m_anims[IThink_Patrol::ANIM_WALK].m_name = "Walk";
    part->m_anims[IThink_Patrol::ANIM_RUN].m_flags = ANIM_CYCLE | ANIM_NO_ROOT_Z;
    part->m_anims[IThink_Patrol::ANIM_RUN].m_name = "Run";
    part->m_anims[IThink_Patrol::ANIM_TURN].m_flags = ANIM_CYCLE | ANIM_NO_ROOT_Z;
    part->m_anims[IThink_Patrol::ANIM_TURN].m_name = "Turn";
}

// 0x800BDD84
void IThink_Patrol::RestoreTarget(IMoveBiPed* a_mover) {
    if (m_isSteering) {
        a_mover->SetTarget(&m_steerSavedTarget);
        m_isSteering = false;
    }
}

// 0x800BDDD8
// Casts a beam in each direction. If any hits a wall, it's sent along the clear one closest to
// its target, or if none is clear the one that gets furthest (like IThinkPlayer::SteerAroundWalls)
void IThink_Patrol::SteerAroundWalls(IMoveBiPed* a_mover) {
    if (!(a_mover->GetFlags() & MOVE_STATE_TO_TARGET)) {
        return;
    }
    CollisionWorld* world = CollisionWorldOf(IComponent::m_owner);
    if (world == 0) {
        return;
    }
    CollisionHit hit;
    Matrix matrix = IComponent::m_owner->m_frame->modelling;
    Vector3 pos(matrix.pos);
    float room = m_avoidRange - m_beamRadius;
    Vector3 dir(*a_mover->GetTarget());
    dir -= pos;
    float length = sqrtf(dir.LengthSquared());
    if (length - m_beamRadius < room) {
        room = length - m_beamRadius;
    }
    if (room <= 0.0f) {
        return;
    }
    Normalize(dir);
    int i;
    for (i = 0; i < ARRAY_SIZE(m_directions); i++) {
        m_directions[i].m_isClear = true;
        Vector3 way(m_directions[i].m_direction);
        m_directions[i].m_dot = Dot(way, dir);
        m_directions[i].m_clearDistance = room;
    }

    // Its own collision object is left out while the beams are cast
    CollisionObject* body = IComponent::m_owner->m_collide->m_object;
    int mask = CollisionMaskOf(body);
    body->m_blockMask = 0;
    bool allClear = true;
    bool allBlocked = true;
    for (i = 0; i < ARRAY_SIZE(m_directions); i++) {
        Vector3 from(pos);
        from.y += 0.3f;
        Vector3 to(m_directions[i].m_direction);
        to *= room;
        to += from;
        from.y += m_beamRadius;
        to.y += m_beamRadius;
        if (world->CastSphere(m_beamRadius, &from, &to, &hit, GROUP_OBJECT,
                              (unsigned int)IComponent::m_owner->m_zones[0]) &&
            fabsf(hit.m_normal.y) < 0.5f) {
            m_directions[i].m_isClear = false;
            from -= hit.m_point;
            m_directions[i].m_clearDistance = sqrtf(from.LengthSquared());
        }
        allClear &= m_directions[i].m_isClear;
        allBlocked &= !m_directions[i].m_isClear;
    }
    IComponent::m_owner->m_collide->m_object->m_blockMask = mask;
    if (allClear) {
        return;
    }

    int best = -1;
    if (allBlocked) {
        float bestDist = -1.0f;
        for (i = 0; i < ARRAY_SIZE(m_directions); i++) {
            if (m_directions[i].m_clearDistance > bestDist) {
                best = i;
                bestDist = m_directions[i].m_clearDistance;
            }
        }
    } else {
        float bestDot = -1.5f;
        for (i = 0; i < ARRAY_SIZE(m_directions); i++) {
            if (m_directions[i].m_isClear && m_directions[i].m_dot > bestDot) {
                best = i;
                bestDot = m_directions[i].m_dot;
            }
        }
    }
    if (best >= 0) {
        Vector3 way(m_directions[best].m_direction);
        way *= 100.0f;
        way += pos;
        m_steerSavedTarget = *a_mover->GetTarget();
        m_isSteering = true;
        a_mover->SetTarget(&way);
    }
}
