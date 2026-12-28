#ifndef GAME_ITHINK_IP_MANAGER_H
#define GAME_ITHINK_IP_MANAGER_H

#include "engine/util/ObjectArray.h"
#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"
#include "engine/physics/CollisionMeshData.h"
#include "engine/world/World.h"
#include "engine/memory/EngineHeap.h"
#include "game/minigames/goolagoon/inflatablepants/IP_Bot.h"
#include "engine/text/TextRenderer.h"
#include "gmThread.h"
#include <math.h>
#include "game/system/CallScriptFunction.h"
#include "gmCallScript.h"

// Inflatable Pants: The manager's think part (IThink_IP_Manager.cpp): it scrolls the camera along the
// course, makes the posts and their nets, sets how many points they're worth, keeps the obstacles and
// the things shaking, pauses them with the game, and has its script functions.
// The file name is made up (the original's isn't known). The script functions' names are real, the
// other names are made up; unknown things keep their address names.

class Camera;
class gmMachine;

// An object that was hit and is still shaking
struct IThink_IP_ManagerShake {
    /* 0x00 */ float m_speed;  // it was hit at
    /* 0x04 */ float m_timeLeft;
    /* 0x08 */ GameObjectHandle m_object;
};

struct IThink_IP_ManagerShake_Node : public IThink_IP_ManagerShake {
    /* 0x0C */ IThink_IP_ManagerShake_Node* m_prev;
    /* 0x10 */ IThink_IP_ManagerShake_Node* m_next;
};

// The things shaking
struct IThink_IP_ManagerShake_List {
    IThink_IP_ManagerShake_List() { m_first = m_last = 0; }
    ~IThink_IP_ManagerShake_List() {
        IThink_IP_ManagerShake_Node* node = m_first;
        while (node != 0) {
            IThink_IP_ManagerShake_Node* next = node->m_next;
            MemFree(node);
            node = next;
        }
        m_first = m_last = 0;
    }
    // Adds a copy at the end
    void Add(const IThink_IP_ManagerShake& a_shake) {
        IThink_IP_ManagerShake_Node* node =
            new (MemAlloc(sizeof(IThink_IP_ManagerShake_Node), 0)) IThink_IP_ManagerShake_Node;
        *static_cast<IThink_IP_ManagerShake*>(node) = a_shake;
        if (m_last == 0) {
            m_first = m_last = node;
            node->m_prev = node->m_next = 0;
        } else {
            m_last->m_next = node;
            node->m_prev = m_last;
            node->m_next = 0;
            m_last = node;
        }
    }
    // Unlinks and frees it
    void Remove(IThink_IP_ManagerShake_Node* a_node) {
        if (a_node->m_prev != 0) {
            a_node->m_prev->m_next = a_node->m_next;
        }
        if (a_node->m_next != 0) {
            a_node->m_next->m_prev = a_node->m_prev;
        }
        if (m_first == a_node) {
            m_first = a_node->m_next;
        }
        if (m_last == a_node) {
            m_last = a_node->m_prev;
        }
        MemFree(a_node);
    }

    /* 0x00 */ IThink_IP_ManagerShake_Node* m_first;
    /* 0x04 */ IThink_IP_ManagerShake_Node* m_last;
};

// An obstacle whose script is told when it bounces (nothing registers one)
struct IThink_IP_ManagerBounce {
    IThink_IP_ManagerBounce(const GameObjectHandle& a_object, float a_riseSpeed)
        : m_object(a_object), m_lastRiseSpeed(a_riseSpeed) {}
    /* 0x00 */ GameObjectHandle m_object;
    /* 0x04 */ float m_lastRiseSpeed;
};

// How an object was moving when the game was paused
struct IThink_IP_ManagerSaved {
    IThink_IP_ManagerSaved()
        : m_acceleration(0.0f, 0.0f, 0.0f), m_velocity(0.0f, 0.0f, 0.0f), m_spin(0.0f, 0.0f, 0.0f),
          m_animSpeed(0.0f), m_moveFlags(0) {}

    /* 0x00 */ Vector3 m_acceleration;
    /* 0x0C */ Vector3 m_velocity;
    /* 0x18 */ Vector3 m_spin;
    /* 0x24 */ float m_animSpeed;
    /* 0x28 */ GameObjectHandle m_object;
    /* 0x2C */ int m_moveFlags;  // MOVE_STATE_ flags
};

// The manager's data
struct IThink_IP_ManagerData : public ScriptedObjectData {
    /* 0x78 */ const char* m_netName;       // the net to make copies of,
    /* 0x7C */ const char* m_postName;      // and the post
    /* 0x80 */ const char* m_followerName;  // the object that follows the camera
    /* 0x84 */ float m_regionSize;          // the point regions are a third of this wide
    /* 0x88 */ Vector3 unk88;               // orange; only copied to unkC4
    /* 0x94 */ Vector3 unk94;               // yellow; only copied to unkC8
    /* 0xA0 */ Vector3 unkA0;               // green; only copied to unkCC
    /* 0xAC */ const char* m_cameraName;
    /* 0xB0 */ float m_scrollSpeed;
    /* 0xB4 */ float m_scrollEndX;          // where the scrolling stops
    /* 0xB8 */ float m_playerSpeed;
    /* 0xBC */ float m_playerAcceleration;
    /* 0xC0 */ float m_flatGroundX;         // where the ground stops changing
    /* 0xC4 */ const char* m_startName;
    /* 0xC8 */ const char* m_finishName;
};

class IThink_IP_Manager : public IThink {
public:
    IThink_IP_Manager();
    virtual ~IThink_IP_Manager();
    virtual void Update(float a_dt);
    virtual void Release();
    // Finds the objects it works with
    virtual bool Activate();
    virtual void Deactivate();

    // NULL if it isn't there
    Camera* GetCamera();
    // Stops or restarts the obstacles, the nets and the players
    void Pause(bool a_isPaused);
    // Stops an object, keeping how it was moving
    void Freeze(GameObjectHandle a_object);
    void ScrollCamera(float a_dt);
    // Moves what follows the camera, and updates the posts near it
    void UpdateNets(bool a_force);
    // The point region a_across from the camera
    int GetRegion(float a_across);
    // Makes a post with a_count nets at a_position; returns the post's trigger
    GameObject* CreateNetWithConfiguration(float a_height, float a_gap, const Vector3* a_position,
                                           int a_count, const char* a_netName);
    // Removes the obstacles that have left the screen, and calls the bouncing ones
    void UpdateObstacles();
    void RegisterCollisionEntity(GameObject* a_object, bool a_isBouncing);
    // Puts a tumbleweed in just past the screen's right edge
    void RegisterTumbleweed(float a_height, GameObject* a_object);
    void UpdateShakes(float a_dt);
    // Plays an animation-controlled object's shake
    void ShakeObject(float a_speed, GameObject* a_object);
    // False once it's over
    bool UpdateShake(float a_dt, IThink_IP_ManagerShake* a_shake);
    // Shows or hides a post and its nets
    void ShowNetPost(IP_NetPost& a_post, bool a_isShown);
    // Shows every post once the scripts move every player
    void CheckShowAllNets();
    // One of the camera's planes (VIEW_PLANE_), kept until the camera scrolls
    Plane GetViewPlane(int a_side);
    float GetGroundHeight(float a_x, float a_z);
    void ClearViewPlanes();
    unsigned int GetFirstPost() const { return m_firstPost; }

    /* 0x28 */ bool m_areAllNetsShown;
    /* 0x2C */ Array<IThink_IP_ManagerBounce> m_bouncers;
    /* 0x3C */ Array<GameObjectHandle> m_obstacles;
    /* 0x4C */ IThink_IP_ManagerShake_List m_shakes;
    /* 0x54 */ float m_scrollSpeedMultiplier;  // the players use it too
    /* 0x58 */ bool m_isPaused;
    /* 0x5C */ Array<IThink_IP_ManagerSaved> m_savedMotions;
    /* 0x6C */ Array<GameObjectHandle> m_nets;
    /* 0x7C */ ObjectArray<IP_NetPost> m_posts;  // in the order they're made: left to right
    /* 0x8C */ const char* m_netName;
    /* 0x90 */ const char* m_postName;
    /* 0x94 */ const char* m_followerName;
    /* 0x98 */ const char* m_cameraName;
    /* 0x9C */ float m_scrollSpeed;
    /* 0xA0 */ float m_scrollEndX;          // where the scrolling stops
    /* 0xA4 */ float m_playerSpeed;         // across; players are brought up to it,
    /* 0xA8 */ float m_playerAcceleration;  // this fast
    /* 0xAC */ float m_flatGroundX;         // where the ground stops changing
    /* 0xB0 */ float m_flatGroundHeight;    // and its height from there
    /* 0xB4 */ GameObjectHandle m_camera;
    /* 0xB8 */ float m_cameraHeight;        // over the ground
    /* 0xBC */ GameObjectHandle m_follower;
    /* 0xC0 */ float m_regionSize;
    /* 0xC4 */ RwRGBA unkC4;  // loaded from the level, never read
    /* 0xC8 */ RwRGBA unkC8;  // loaded from the level, never read
    /* 0xCC */ RwRGBA unkCC;  // loaded from the level, never read
    /* 0xD0 */ const char* m_startName;
    /* 0xD4 */ const char* m_finishName;
    /* 0xD8 */ GameObjectHandle m_start;  // the ends of the course
    /* 0xDC */ GameObjectHandle m_finish;
    /* 0xE0 */ unsigned int m_firstPost;  // the first post still shown
    /* 0xE4 */ Plane m_viewPlanes[6];
};

IThink* CreateIThink_IP_Manager(GameObject* a_object, ObjectData* a_data);
// How tall the object's collision is (0 if it has none)
float GetNetHeight(GameObject* a_object);
// The key of a post trigger's script entry for its net a_index
String IP_GetNetKey(int a_index);

void BindIPManagerLib(gmMachine* a_machine);

// Named after their script functions (real); the gmf prefix is made up
int gmfIP_CreateNetWithConfiguration(gmThread* a_thread);
int gmfIP_GetNetCountFromTrigger(gmThread* a_thread);
int gmfIP_GetNetFromTrigger(gmThread* a_thread);
int gmfIP_GetNetHeight(gmThread* a_thread);
int gmfIP_RegisterTumbleweed(gmThread* a_thread);
int gmfIP_RegisterCollisionEntity(gmThread* a_thread);
int gmfIP_SetScrollSpeedMultiplier(gmThread* a_thread);
int gmfIP_Pause(gmThread* a_thread);
int gmfIP_GetProportionAlongCourse(gmThread* a_thread);

// 0x801C080C
// Calls o's script function name with a number
// Calls a_object's script function a_name with a number
inline void IP_CallScriptWithNumber(const GameObject* a_object, const char* a_name, const int& a_value) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamInt(a_value);
        gmCallScript::End();
    }
}

#endif
