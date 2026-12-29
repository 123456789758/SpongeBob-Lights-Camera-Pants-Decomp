// Inflatable Pants: The manager's think part: it scrolls the camera along the course, makes the posts
// and their nets and shows the ones near it, keeps the obstacles and the things shaking, and has its
// script functions.
// The file name is made up (the original's isn't known). The script functions' names are real, the
// other names are made up; unknown things keep their address names.
#include "engine/util/ObjectArray.h"
#include "game/system/SBLevel.h"
#include "game/minigames/goolagoon/inflatablepants/IThink_IP_Manager.h"
#include "game/minigames/goolagoon/inflatablepants/IPPlayer.h"
#include "game/objects/IThink_AnimControl.h"
#include "game/minigames/goolagoon/inflatablepants/IThink_IP_Player.h"
#include "game/util/MotionUtil.h"
#include "game/util/ObjectUtil.h"
#include "game/system/SBZone.h"
#include "engine/physics/CollisionObject.h"
#include "engine/animation/AnimClip.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/camera/Camera.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMovePhysics.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/World.h"
#include "game/rendering/Viewport.h"
#include "engine/world/Zone.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/Origin.h"
#include "gmMachine.h"
#include "gmCallScript.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "engine/input/Input.h"
#include "game/system/CallScriptFunction.h"
#include "game/UnlockIds.h"
#include "game/system/GameObjectType.h"
#include "gmVector3Lib.h"
#include "engine/macros.h"
#include "engine/world/ObjectWorld.h"

extern "C" {
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* matrix, const void* tolerance);
}

extern gmType GM_VECTOR3;

const char* g_ipPointAllocationKey = "m_pointAllocation";
const char* g_ipPointRegionKey = "m_pointRegion";
const char* g_ipNetObjectCountKey = "m_netObjectCount";
const char* g_ipNetObjectNameKey = "m_netObjectName";
int g_ipNoNetCount = -1;

inline Vector3::Vector3() {}

// IntersectPlane (Plane.h) for a camera's plane
static inline bool PlaneCross(const ViewPlane& a_plane, const Vector3& a_position,
                              const Vector3& a_direction, float* a_distance) {
    float facing = Dot(a_plane.m_normal, a_direction);
    if (fabsf(facing) < 1.0e-6f) {
        return false;
    }
    *a_distance = -((Dot(a_plane.m_normal, a_position) - a_plane.m_distance) / facing);
    return true;
}

extern Input* g_input;
extern gmFunctionEntry s_IP_ManagerLib[9];
extern const char* g_ipPointAllocationKey;

// 0x801BCAB8
IThink_IP_Manager::IThink_IP_Manager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
    m_areAllNetsShown = false;
    m_flatGroundHeight = 3.4028235e38f;
    m_netName = 0;
    m_postName = 0;
    m_followerName = 0;
    m_follower.m_value = 0;
    m_camera.m_value = 0;
    m_regionSize = 0.0f;
    m_cameraHeight = -1.0f;
    //! @bug: the value and the size are swapped, so nothing is written (the factory sets all three
    //! later, and nothing reads them)
#if FIX_BUGS
    memset(&unkC4, 0, sizeof(unkC4));
    memset(&unkC8, 0, sizeof(unkC8));
    memset(&unkCC, 0, sizeof(unkCC));
#else
    memset(&unkC4, sizeof(unkC4), 0);
    memset(&unkC8, sizeof(unkC8), 0);
    memset(&unkCC, sizeof(unkCC), 0);
#endif
    m_cameraName = 0;
    m_scrollSpeed = 0.0f;
    m_scrollEndX = 9999.0f;
    m_playerSpeed = 0.0f;
    m_playerAcceleration = 0.0f;
    m_scrollSpeedMultiplier = 1.0f;
    m_isPaused = false;
    m_startName = 0;
    m_finishName = 0;
    m_firstPost = 0;
    ClearViewPlanes();
}

// 0x801BCC38
IThink_IP_Manager::~IThink_IP_Manager() {
}

// 0x801BCD64
IThink* CreateIThink_IP_Manager(GameObject* a_object, ObjectData* a_data) {
    IThink_IP_Manager* think = (IThink_IP_Manager*)MemAlloc(sizeof(IThink_IP_Manager), 0);
    new (think) IThink_IP_Manager;
    think->SetOwner(a_object);
    IThink_IP_ManagerData* data = static_cast<IThink_IP_ManagerData*>(a_data);
    think->m_netName = data->m_netName;
    think->m_postName = data->m_postName;
    think->m_followerName = data->m_followerName;
    think->m_regionSize = data->m_regionSize;
    think->unkC4 = VectorToColor(&data->unk88, 255);
    think->unkC8 = VectorToColor(&data->unk94, 255);
    think->unkCC = VectorToColor(&data->unkA0, 255);
    think->m_cameraName = data->m_cameraName;
    think->m_scrollSpeed = data->m_scrollSpeed;
    think->m_scrollEndX = data->m_scrollEndX;
    think->m_playerSpeed = data->m_playerSpeed;
    think->m_playerAcceleration = data->m_playerAcceleration;
    think->m_flatGroundX = data->m_flatGroundX;
    think->m_startName = data->m_startName;
    think->m_finishName = data->m_finishName;
    BindIPManagerLib(g_scriptMachine);
    return think;
}

// 0x801BCECC
void IThink_IP_Manager::Release() {
    this->~IThink_IP_Manager();
    MemFree(this);
}

// 0x801BCF10
Camera* IThink_IP_Manager::GetCamera() {
    if (m_camera.m_value == 0) {
        if (IComponent::m_owner != 0 && IComponent::m_owner->m_world != 0) {
            GameObject* object = IComponent::m_owner->m_world->FindObject(m_cameraName);
            if (object->GetType() == GOT_CAMERA) {
                m_camera = object;
                return static_cast<Camera*>(object);
            }
        }
        return 0;
    }
    return static_cast<Camera*>(GetObject(m_camera));
}

// 0x801BCFD8
void IThink_IP_Manager::Update(float a_dt) {
    if (!m_isPaused && IComponent::m_owner->m_world != 0) {
        UpdateNets(false);
        UpdateObstacles();
        UpdateShakes(a_dt);
        ScrollCamera(a_dt);
    }
}

static inline IMove* MoverOf(const GameObject* a_object) {
    return a_object->m_move;
}

// Gives a stopped object back the way it was moving and animating
static inline void Unfreeze(IThink_IP_ManagerSaved& a_saved) {
    GameObject* object = GetObject(a_saved.m_object);
    if (object != 0) {
        IMove* mover = MoverOf(object);
        AnimController* anim = object->m_animate != 0 ? object->m_animate->m_controller : 0;
        if (mover != 0) {
            mover->SetFlags(a_saved.m_moveFlags);
            if (mover->GetType() == 1) {
                IMovePhysics* body = static_cast<IMovePhysics*>(mover);
                body->SetAcceleration(&a_saved.m_acceleration);
                body->SetVelocity(0.0f, &a_saved.m_velocity);
                Vector3 spin = a_saved.m_spin;
                spin *= 57.295776f;
                body->SetSpin(0.0f, &spin);
            }
        }
        if (anim != 0) {
            anim->SetPlaySpeed(a_saved.m_animSpeed);
        }
    }
}

// 0x801BD050
void IThink_IP_Manager::Pause(bool a_isPaused) {
    if (m_isPaused == a_isPaused) {
        return;
    }
    m_isPaused = a_isPaused;
    if (a_isPaused) {
        int i;
        for (i = 0; i < m_obstacles.m_size; i++) {
            Freeze(m_obstacles.m_data[i]);
        }
        for (i = 0; i < m_nets.m_size; i++) {
            Freeze(m_nets.m_data[i]);
        }
        SBLevel* world = static_cast<SBLevel*>(g_world);
        if (world != 0) {
            for (i = 0; i < world->m_playerObjects.m_size; i++) {
                if (world->GetPlayerObjects()[i].m_value != 0) {
                    Freeze(world->GetPlayerObjects()[i]);
                }
            }
        }
    } else {
        for (unsigned int i = 0; i < m_savedMotions.m_size; i++) {
            Unfreeze(m_savedMotions.m_data[i]);
        }
        m_savedMotions.Resize(0);
    }
}

// 0x801BD2CC
void IThink_IP_Manager::Freeze(GameObjectHandle a_object) {
    GameObject* object = GetObject(a_object);
    if (object == 0) {
        return;
    }
    IMove* mover;
    AnimController* anim;
    mover = object->m_move;
    if (object->m_animate != 0) {
        anim = object->m_animate->m_controller;
    } else {
        anim = 0;
    }
    IThink_IP_ManagerSaved saved;
    saved.m_object = a_object;
    if (mover != 0) {
        saved.m_moveFlags = mover->GetFlags();
        mover->SetFlags(0);
        if (mover->GetType() == 1) {
            IMovePhysics* body = static_cast<IMovePhysics*>(mover);
            saved.m_acceleration = body->m_acceleration;
            saved.m_velocity = *body->GetVelocity();
            saved.m_spin = body->GetSpin();
            body->SetAcceleration(&g_origin);
            body->SetVelocity(0.0f, &g_origin);
            body->SetSpin(0.0f, &g_origin);
        }
    }
    if (anim != 0) {
        saved.m_animSpeed = anim->m_playSpeed;
        anim->SetPlaySpeed(0.0f);
    }
    m_savedMotions.Add(saved);
}

// 0x801BD574
// Keeps the camera's height over the ground as it goes
void IThink_IP_Manager::ScrollCamera(float a_dt) {
    Camera* camera = GetCamera();
    if (camera == 0 || camera->m_move == 0 || camera->m_move->GetType() != 1) {
        return;
    }
    Matrix matrix = camera->m_frame->modelling;
    float cameraX = matrix.pos.x;
    float cameraY = matrix.pos.y;
    float cameraZ = matrix.pos.z;
    if (m_cameraHeight < 0.0f) {
        m_cameraHeight = cameraY - GetGroundHeight(cameraX, cameraZ);
    } else {
        cameraY = m_cameraHeight + GetGroundHeight(cameraX, cameraZ);
        if (cameraX < m_scrollEndX) {
            cameraX += a_dt * (m_scrollSpeed * m_scrollSpeedMultiplier);
        }
        matrix.pos.x = cameraX;
        matrix.pos.y = cameraY;
        matrix.pos.z = cameraZ;
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(camera->m_frame, &matrix, 0);
    }
    ClearViewPlanes();
}

// 0x801BD7DC
// Moves what follows the camera, gives the nets their points and calls the triggers'
// OnPointRegionChanged, and shows the posts near the camera
void IThink_IP_Manager::UpdateNets(bool a_force) {
    GameObject* follower = GetObject(m_follower);
    if (follower == 0) {
        return;
    }
    Viewport* view = g_viewportManager->GetFirstViewport();
    Camera* camera = view != 0 ? view->GetCamera() : 0;
    if (camera == 0) {
        return;
    }
    Matrix matrix = follower->m_frame->modelling;
    float cameraX = camera->m_frame->modelling.pos.x;
    Vector3 pos(matrix.pos);
    if (pos.x == cameraX && !a_force) {
        return;
    }
    pos.x = cameraX;
    matrix.pos.x = pos.x;
    matrix.pos.y = pos.y;
    matrix.pos.z = pos.z;
    RwMatrixOptimize(&matrix, 0);
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(follower->m_frame, &matrix, 0);

    bool isFirstFound = false;
    for (unsigned int i = m_firstPost; i < m_posts.m_size; i++) {
        IP_NetPost& post = m_posts[i];
        int region = GetRegion(post.m_pos.x - cameraX);
        for (unsigned int j = 0; j < post.m_nets.m_size; j++) {
            const IP_Net& entry = post.m_nets.m_data[j];
            GameObject* net = GetObject(entry.m_object);
            if (net != 0 && net->m_render != 0) {
                if (region >= 1) {
                    net->GetOrCreateScript()->SetInt(g_ipPointAllocationKey, 3);
                } else if (region == 0) {
                    net->GetOrCreateScript()->SetInt(g_ipPointAllocationKey, 2);
                } else if (region <= -1) {
                    net->GetOrCreateScript()->SetInt(g_ipPointAllocationKey, 1);
                }
            }
        }
        GameObject* trigger = GetObject(post.m_trigger);
        if (trigger != 0) {
            gmMachine* machine = g_scriptMachine;
            bool changed = true;
            gmVariable oldRegion = trigger->GetOrCreateScript()->m_table.Get(machine, g_ipPointRegionKey);
            if (oldRegion.m_type == GM_INT) {
                changed = oldRegion.m_value.m_int != region;
            }
            if (changed) {
                trigger->GetOrCreateScript()->SetInt(g_ipPointRegionKey, region);
                if (labs(region) <= 4) {
                    IP_CallScriptWithNumber(trigger, "OnPointRegionChanged", region);
                }
            }
        }
        if (!m_areAllNetsShown) {
            if (labs(region) <= 3) {
                ShowNetPost(post, true);
                if (!isFirstFound) {
                    m_firstPost = i;
                    isFirstFound = true;
                }
            } else {
                if (isFirstFound) {
                    break;
                }
                ShowNetPost(post, false);
            }
        }
    }
}

// 0x801BDB98
// The point region: 0 the middle one, positive to the right
int IThink_IP_Manager::GetRegion(float a_across) {
    float sixths = a_across / (m_regionSize / 6.0f);
    if (sixths > 0.0f) {
        return floorf((1.0f + sixths) / 2.0f);
    }
    return ceilf((sixths - 1.0f) / 2.0f);
}

// 0x801BDC1C
bool IThink_IP_Manager::Activate() {
    if (m_followerName != 0) {
        GameObject* object = IComponent::m_owner->m_world->FindObject(m_followerName);
        if (object != 0) {
            m_follower = object->m_handle;
        }
    }
    if (m_startName != 0) {
        GameObject* object = g_world->FindObject(m_startName);
        if (object != 0) {
            m_start = object->m_handle;
        }
    }
    if (m_finishName != 0) {
        GameObject* object = g_world->FindObject(m_finishName);
        if (object != 0) {
            m_finish = object->m_handle;
        }
    }
    return true;
}

// 0x801BDCB8
void IThink_IP_Manager::Deactivate() {
}

static inline World* WorldOf(GameObject* a_object) {
    return a_object->m_world;
}

// 0x801BDCBC
// The post goes a_height above the ground; the nets hang under each other from there, a_gap apart
GameObject* IThink_IP_Manager::CreateNetWithConfiguration(float a_height, float a_gap, const Vector3* a_position,
                                                          int a_count, const char* a_netName) {
    float postY, postZ, postX;
    postX = a_position->x;
    postZ = a_position->z;
    postY = a_height + GetGroundHeight(postX, postZ);
    const char* zoneName = GetZoneName(IComponent::m_owner);
    World* world = WorldOf(IComponent::m_owner);
    if (a_netName == 0) {
        a_netName = m_netName;
    }
    if (a_netName == 0 || strlen(a_netName) == 0) {
        return 0;
    }
    if (world != 0 && m_postName != 0 && a_netName != 0 && zoneName != 0) {
        GameObject* post = world->CreateObject(m_postName, 0, zoneName, true);
        GameObject* trigger = 0;
        if (post != 0) {
            IHierarchy* child = post->GetOrCreateHierarchy()->GetFirstChild();
            while (child != 0 && child->GetOwner() != 0 && child->GetOwner()->GetType() != GOT_TRIGGER) {
                child = child->GetNextSibling();
            }
            trigger = child != 0 ? child->GetOwner() : 0;

            Vector3 offset(0.0f, 0.0f, 0.0f);
            if (trigger != 0) {
                offset = trigger->m_frame->modelling.pos;
            }
            Matrix matrix = post->m_frame->modelling;
            matrix.pos.x = postX;
            matrix.pos.y = postY;
            matrix.pos.z = postZ;
            world->MoveObject(post, IComponent::m_owner->m_zones[0], &matrix);
            if (trigger != 0) {
                matrix.pos.x = postX + offset.x;
                matrix.pos.y = postY + offset.y;
                matrix.pos.z = postZ + offset.z;
                world->MoveObject(trigger, IComponent::m_owner->m_zones[0], &matrix);
            }

            IP_NetPost netPost;
            netPost.m_post = post->m_handle;
            netPost.m_pos.x = postX;
            netPost.m_pos.y = postY;
            netPost.m_pos.z = postZ;
            netPost.m_gap = a_gap;
            // Makes room for them
            netPost.m_nets.Resize(a_count);
            netPost.m_nets.Resize(0);
            netPost.m_isShown = true;
            netPost.m_height = a_height;
            if (trigger != 0) {
                netPost.m_trigger = trigger->m_handle;
                trigger->GetOrCreateScript()->SetInt(g_ipNetObjectCountKey, a_count);
            }
            for (int i = 0; i < a_count; i++) {
                GameObject* net = world->CreateObject(a_netName, 0, zoneName, true);
                if (net != 0) {
                    if (trigger != 0) {
                        String key(IP_GetNetKey(i));
                        trigger->GetOrCreateScript()->SetString(key.CStr(), net->m_name.CStr());
                    }
                    float netHeight = GetNetHeight(net);
                    postY -= netHeight;
                    m_nets.Add(net->m_handle);
                    if (world != 0) {
                        matrix = net->m_frame->modelling;
                        matrix.pos.x = postX;
                        matrix.pos.y = postY;
                        matrix.pos.z = postZ;
                        world->MoveObject(net, IComponent::m_owner->m_zones[0], &matrix);
                    }
                    IP_Net entry;
                    entry.m_object = net->m_handle;
                    entry.m_pos.x = postX;
                    entry.m_pos.y = postY;
                    entry.m_pos.z = postZ;
                    entry.m_top = netHeight;
                    entry.m_bottom = 0.0f;
                    netPost.m_nets.Add(entry);
                }
                postY -= a_gap;
            }
            m_posts.Add(netPost);
            ShowNetPost(netPost, m_areAllNetsShown);
        }
        return trigger;
    }
    return 0;
}

// 0x801BE368
float GetNetHeight(GameObject* a_object) {
    float height = 0.0f;
    if (a_object->m_collide != 0 && a_object->m_collide->m_object != 0) {
        height = 2.0f * a_object->m_collide->m_object->m_extent.y;
    }
    return height;
}

// 0x801BE394
String IP_GetNetKey(int a_index) {
    String key;
    key.Format("%s%d", g_ipNetObjectNameKey, a_index);
    return key;
}

// Which side of the plane a point is on: 1 in front, 2 behind, 0 on it
static inline int PlaneSide(const ViewPlane& a_plane, const Vector3& a_position) {
    float distance = Dot(a_plane.m_normal, a_position) - a_plane.m_distance;
    if (distance > 1.0e-6f) {
        return 1;
    }
    if (distance < -1.0e-6f) {
        return 2;
    }
    return 0;
}

// 0x801BE408
void IThink_IP_Manager::UpdateObstacles() {
    Camera* camera = GetCamera();
    World* world = g_world;
    if (camera == 0 || world == 0) {
        return;
    }
    ViewPlane plane;
    camera->GetViewPlane(VIEW_PLANE_PLUS_X, &plane);
    unsigned int i;
    for (i = 0; i < m_obstacles.m_size;) {
        GameObject* object = GetObject(m_obstacles.m_data[i]);
        if (object != 0 && object->m_render != 0) {
            Vector3 pos(object->m_frame->modelling.pos);
            if (object->m_render->m_drawnFrame != world->m_drawFrame &&
                PlaneSide(plane, pos + Vector3(1.0f, 0.0f, 0.0f)) == 1) {
                m_obstacles.RemoveAt(i);
                QueueDestroy(g_world, object);
                continue;
            }
        }
        i++;
    }
    for (i = 0; i < m_bouncers.m_size;) {
        IThink_IP_ManagerBounce& bouncer = m_bouncers.m_data[i];
        GameObject* object = GetObject(bouncer.m_object);
        if (object == 0) {
            m_bouncers.RemoveAt(i);
        } else {
            float riseSpeed = static_cast<IMovePhysics*>(object->m_move)->GetVelocity()->y;
            if (bouncer.m_lastRiseSpeed < 0.0f && riseSpeed >= 0.0f) {
                CallScriptFunction(object, "OnBounce");
            }
            bouncer.m_lastRiseSpeed = riseSpeed;
            i++;
        }
    }
}

// 0x801BE7B8
void IThink_IP_Manager::RegisterCollisionEntity(GameObject* a_object, bool a_isBouncing) {
    m_obstacles.Add(a_object->m_handle);
    if (a_isBouncing) {
        m_bouncers.Add(IThink_IP_ManagerBounce(a_object->m_handle, 0.0f));
    }
    if (m_isPaused) {
        Freeze(a_object->m_handle);
    }
}

// 0x801BE8B4
// a_height is over the ground; below 0: the object keeps its own height. No script gets here.
void IThink_IP_Manager::RegisterTumbleweed(float a_height, GameObject* a_object) {
    if (a_object == 0) {
        return;
    }
    RegisterCollisionEntity(a_object, false);
    World* world = g_world;
    Camera* camera = GetCamera();
    if (world != 0 && camera != 0) {
        Matrix matrix = a_object->m_frame->modelling;
        float newX = matrix.pos.x;
        float newY = matrix.pos.y;
        float newZ = matrix.pos.z;
        ViewPlane plane;
        camera->GetViewPlane(VIEW_PLANE_MINUS_X, &plane);
        float distance;
        if (PlaneCross(plane, Vector3(newX, newY, newZ), Vector3(1.0f, 0.0f, 0.0f), &distance)) {
            newX += distance;
            float radius = GetObjectRadius(a_object);
            newX += 1.0f + radius;
            if (a_height >= 0.0f) {
                newY = radius + (a_height + GetGroundHeight(newX, newZ));
            }
            matrix.pos.x = newX;
            matrix.pos.y = newY;
            matrix.pos.z = 0.0f;
            world->MoveObject(a_object, a_object->m_zones[0], &matrix);
        }
    }
}

// 0x801BEB7C
void IThink_IP_Manager::UpdateShakes(float a_dt) {
    IThink_IP_ManagerShake_Node* node = m_shakes.m_first;
    while (node != 0) {
        if (UpdateShake(a_dt, node)) {
            StepNode(node);
        } else {
            IThink_IP_ManagerShake_Node* dead = node;
            if (dead != 0) {
                StepNode(node);
                m_shakes.Remove(dead);
            }
        }
    }
}

// 0x801BEC58
void IThink_IP_Manager::ShakeObject(float a_speed, GameObject* a_object) {
    if (a_object->GetType() != GOT_ANIM_CONTROL_OBJECT) {
        return;
    }
    IThink_AnimControl* animControl = static_cast<IThink_AnimControl*>(a_object->m_think);
    if (animControl == 0) {
        return;
    }
    IThink_IP_ManagerShake_Node* node = m_shakes.m_first;
    while (node != 0) {
        if (node->m_object == a_object->m_handle) {
            break;
        }
        StepNode(node);
    }
    float duration = animControl->m_anims[1].m_anim != 0 ? animControl->m_anims[1].m_anim->m_duration : 0.0f;
    if (node != 0) {
        node->m_speed = a_speed;
        node->m_timeLeft = duration;
        if (animControl->m_anims[1].m_blend != 0) {
            SetAnimPhase(animControl->m_anims[1], 0.0f);
        }
        UpdateShake(0.0f, node);
    } else {
        IThink_IP_ManagerShake shake;
        shake.m_object = a_object->m_handle;
        shake.m_speed = a_speed;
        shake.m_timeLeft = duration;
        m_shakes.Add(shake);
        UpdateShake(0.0f, &shake);
    }
}

// 0x801BEDF0
bool IThink_IP_Manager::UpdateShake(float a_dt, IThink_IP_ManagerShake* a_shake) {
    GameObject* object = GetObject(a_shake->m_object);
    if (object == 0 || object->GetType() != GOT_ANIM_CONTROL_OBJECT || object->m_think == 0) {
        return false;
    }
    IThink_AnimControl* animControl = static_cast<IThink_AnimControl*>(object->m_think);
    a_shake->m_timeLeft -= a_dt;
    if (a_shake->m_timeLeft < 0.0f) {
        animControl->SetWeights(1.0f, -1.0f, -1.0f);
        return false;
    }
    animControl->SetWeights(-1.0f, 1.0f, -1.0f);
    return true;
}

// Stops a part updating, or lets it again
static inline void SetUpdateOff(IThink* a_part, bool a_isOff) {
    if (a_isOff) {
        a_part->m_updateFlags |= UPDATE_IF_DRAWN;
    } else {
        a_part->m_updateFlags &= ~UPDATE_IF_DRAWN;
    }
}

static inline GameObject* NetObjectOf(const IP_Net& a_net) {
    return GetObject(a_net.m_object);
}

// 0x801BEEE4
void IThink_IP_Manager::ShowNetPost(IP_NetPost& a_post, bool a_isShown) {
    if (a_isShown == a_post.m_isShown) {
        return;
    }
    for (unsigned int i = 0; i < a_post.m_nets.m_size; i++) {
        const IP_Net& entry = a_post.m_nets.m_data[i];
        GameObject* net = NetObjectOf(entry);
        if (net->m_think != 0) {
            SetUpdateOff(net->m_think, !a_isShown);
        }
        SetUpdateOff(net->m_render, !a_isShown);
        net->m_render->Enable(a_isShown);
        net->m_collide->Enable(a_isShown);
    }
    GameObject* trigger = GetObject(a_post.m_trigger);
    if (trigger->m_collide != 0) {
        trigger->m_collide->Enable(a_isShown);
    }
    GameObject* post = GetObject(a_post.m_post);
    post->m_render->Enable(a_isShown);
    a_post.m_isShown = a_isShown;
}

// NULL if it's gone
static inline IPPlayer* PlayerOf(const GameObjectHandle& a_player) {
    GameObjectHandle handle(a_player);
    GameObject* object = GetObject(handle);
    if (object != 0) {
        return static_cast<IPPlayer*>(object);
    }
    return 0;
}

// Whether the scripts move every player
static inline bool AreAllScripted(SBLevel* a_level) {
    for (int i = 0; i < a_level->m_playerObjects.m_size; i++) {
        if (a_level->GetPlayerObjects()[i].m_value != 0) {
            if (!PlayerOf(a_level->GetPlayerObjects()[i])->GetThink()->m_scriptedState) {
                return false;
            }
        }
    }
    return true;
}

// Shows or hides every post, if that's a change
static inline void ShowAllNets(IThink_IP_Manager* a_manager, bool a_isShown) {
    if (a_isShown != a_manager->m_areAllNetsShown) {
        a_manager->m_areAllNetsShown = a_isShown;
        a_manager->m_firstPost = 0;
        for (unsigned int i = 0; i < a_manager->m_posts.m_size; i++) {
            a_manager->ShowNetPost(a_manager->m_posts.m_data[i], a_isShown);
        }
        a_manager->UpdateNets(true);
    }
}

// 0x801BF0A8
void IThink_IP_Manager::CheckShowAllNets() {
    ShowAllNets(this, AreAllScripted(static_cast<SBLevel*>(g_world)));
}

// 0x801BF344
Plane IThink_IP_Manager::GetViewPlane(int a_side) {
    Plane& plane = m_viewPlanes[a_side];
    if (IsZero(plane.m_normal)) {
        // writing a Plane through a ViewPlane pointer is undefined
#if AVOID_UB
        ViewPlane viewPlane;
        GetCamera()->GetViewPlane(a_side, &viewPlane);
        plane.m_normal = viewPlane.m_normal;
        plane.m_distance = viewPlane.m_distance;
#else
        GetCamera()->GetViewPlane(a_side, reinterpret_cast<ViewPlane*>(&plane));
#endif
    }
    return plane;
}

// 0x801BF47C
// Past m_flatGroundX it's the height at that x
float IThink_IP_Manager::GetGroundHeight(float a_x, float a_z) {
    if (3.4028235e38f == m_flatGroundHeight) {
        m_flatGroundHeight = GetFloorHeight(IComponent::m_owner, m_flatGroundX, 0.0f, 0.0f);
    }
    if (a_x >= m_flatGroundX) {
        return m_flatGroundHeight;
    }
    return GetFloorHeight(IComponent::m_owner, a_x, a_z, 0.0f);
}

// 0x801BF520
void IThink_IP_Manager::ClearViewPlanes() {
    for (int i = 0; i < ARRAY_SIZE(m_viewPlanes); i++) {
        m_viewPlanes[i].m_normal.x = 0.0f;
        m_viewPlanes[i].m_normal.y = 0.0f;
        m_viewPlanes[i].m_normal.z = 0.0f;
        m_viewPlanes[i].m_distance = 0.0f;
    }
}

// The think part of the script thread's object (NULL if it isn't the manager)
static inline IThink_IP_Manager* ManagerOf(gmThread* a_thread) {
    GameObject* object = static_cast<GameObject*>(a_thread->ThisUser_NoChecks());
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_IP_MANAGER) {
        return 0;
    }
    return static_cast<IThink_IP_Manager*>(object->m_think);
}

// A parameter as a float (false if it isn't a number)
static inline bool GetNumberParam(gmThread* a_thread, int a_index, float& a_out) {
    if (a_thread->ParamType(a_index) == GM_INT) {
        a_out = static_cast<float>(a_thread->Param(a_index).m_value.m_int);
        return true;
    }
    if (a_thread->ParamType(a_index) == GM_FLOAT) {
        a_out = a_thread->Param(a_index).m_value.m_float;
        return true;
    }
    return false;
}

// Returns an object to the script
static inline void PushObject(gmThread* a_thread, GameObject* a_object) {
    a_thread->PushUser(a_object->GetOrCreateScript()->GetUserObject());
}

// 0x801BF588
// Script: (position, height, net count, gap, [net's name]); returns the post's trigger
int gmfIP_CreateNetWithConfiguration(gmThread* a_thread) {
    IThink_IP_Manager* manager = ManagerOf(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(4);
    GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, position, 0);
    float height;
    if (!GetNumberParam(a_thread, 1, height)) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(count, 2);
    float gap = 0.0f;
    if (!GetNumberParam(a_thread, 3, gap)) {
        return GM_EXCEPTION;
    }
    const char* name = 0;
    if (a_thread->GetNumParams() > 4) {
        GM_CHECK_STRING_PARAM(given, 4);
        name = given;
    }
    GameObject* trigger = manager->CreateNetWithConfiguration(height, gap, position, count, name);
    if (trigger != 0) {
        PushObject(a_thread, trigger);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801BF7D8
// Script: (trigger); how many nets its post has. No script calls it.
int gmfIP_GetNetCountFromTrigger(gmThread* a_thread) {
    IThink_IP_Manager* manager = ManagerOf(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, trigger, 0);
    if (trigger != 0) {
        int count = trigger->m_script->GetInt(g_ipNetObjectCountKey, g_ipNoNetCount);
        if (count >= 0) {
            a_thread->PushInt(count);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x801BF90C
// Script: (trigger, index); a net of its post
int gmfIP_GetNetFromTrigger(gmThread* a_thread) {
    IThink_IP_Manager* manager = ManagerOf(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, trigger, 0);
    GM_CHECK_INT_PARAM(index, 1);
    if (trigger != 0) {
        String key(IP_GetNetKey(index));
        const char* name = trigger->m_script->GetString(key.CStr(), 0);
        World* world = manager->IComponent::m_owner->m_world;
        if (name != 0) {
            if (world != 0) {
                GameObject* net = world->FindObject(name);
                if (net != 0) {
                    PushObject(a_thread, net);
                    return GM_OK;
                }
            }
        }
    }
    return GM_EXCEPTION;
}

// 0x801BFACC
// Script: (object); how tall its collision is
int gmfIP_GetNetHeight(gmThread* a_thread) {
    IThink_IP_Manager* manager = ManagerOf(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, object, 0);
    if (object != 0) {
        a_thread->PushFloat(GetNetHeight(object));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801BFC0C
// Script: (tumbleweed, [height]). Leftover: no script calls it, and the thread that would make
// tumbleweeds is commented out in the script, so none appear
int gmfIP_RegisterTumbleweed(gmThread* a_thread) {
    IThink_IP_Manager* manager = ManagerOf(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, object, 0);
    float height = -1.0f;
    if (a_thread->GetNumParams() > 1) {
        GM_CHECK_FLOAT_PARAM(given, 1);
        height = given;
    }
    if (object != 0) {
        ICollide* collision = object->m_collide;
        if (collision == 0 || collision->m_object == 0 || collision->m_object->m_kind != KIND_SPHERE) {
            return GM_EXCEPTION;
        }
        manager->RegisterTumbleweed(height, object);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801BFD88
// Script: (object, [bounces]); adds an obstacle
int gmfIP_RegisterCollisionEntity(gmThread* a_thread) {
    IThink_IP_Manager* manager = ManagerOf(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, object, 0);
    if (object != 0) {
        bool isBouncing = false;
        if (a_thread->GetNumParams() > 1) {
            GM_CHECK_INT_PARAM(given, 1);
            isBouncing = given != 0;
        }
        manager->RegisterCollisionEntity(object, isBouncing);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801BFEA8
// Script: (multiplier)
int gmfIP_SetScrollSpeedMultiplier(gmThread* a_thread) {
    IThink_IP_Manager* manager = ManagerOf(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(multiplier, 0);
    manager->m_scrollSpeedMultiplier = multiplier;
    return GM_OK;
}

// 0x801BFFB8
// Script: (pause)
int gmfIP_Pause(gmThread* a_thread) {
    IThink_IP_Manager* manager = ManagerOf(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(isPaused, 0);
    manager->Pause(isPaused != 0);
    return GM_OK;
}

// 0x801C009C
// Script: (position); how far along from the start to the finish, 0 to 1
int gmfIP_GetProportionAlongCourse(gmThread* a_thread) {
    IThink_IP_Manager* manager = ManagerOf(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, point, 0);
    GameObject* startObject = LookUpHandle(manager->m_start);
    GameObject* finishObject = GetObject(manager->m_finish);
    if (startObject != 0 && finishObject != 0) {
        Vector3 start(startObject->m_frame->modelling.pos);
        Vector3 end(finishObject->m_frame->modelling.pos);
        float startX = start.x;
        float endX = end.x;
        if (endX > startX) {
            a_thread->PushFloat(Clamp((point->x - startX) / (endX - startX), 0.0f, 1.0f));
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

gmFunctionEntry s_IP_ManagerLib[] = {
    {"IP_CreateNetWithConfiguration", gmfIP_CreateNetWithConfiguration},
    {"IP_GetNetCountFromTrigger", gmfIP_GetNetCountFromTrigger},
    {"IP_GetNetFromTrigger", gmfIP_GetNetFromTrigger},
    {"IP_GetNetHeight", gmfIP_GetNetHeight},
    {"IP_RegisterTumbleweed", gmfIP_RegisterTumbleweed},
    {"IP_RegisterCollisionEntity", gmfIP_RegisterCollisionEntity},
    {"IP_SetScrollSpeedMultiplier", gmfIP_SetScrollSpeedMultiplier},
    {"IP_Pause", gmfIP_Pause},
    {"IP_GetProportionAlongCourse", gmfIP_GetProportionAlongCourse},
};

// 0x801C0260
void BindIPManagerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_IP_ManagerLib, ARRAY_SIZE(s_IP_ManagerLib));
}
