#ifndef GAME_ITHINK_GL_MANAGER_H
#define GAME_ITHINK_GL_MANAGER_H

#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"
#include "engine/files/ResourceSystem.h"
#include "engine/memory/EngineHeap.h"
#include <new>

// Goo-ladiators: the manager of the arena (a large platform surrounded by goo): the riders, the
// pinballs (tyres that bump them) and their shadows, the power-ups (leftover, never made), and goo
// streams that meet (which, without FIX_BUGS, never happens, by a bug).
// The file name is made up (the original's isn't known). The names are made up (IThink_GL_Manager
// after the level's GL_Manager object).

class gmMachine;
class CollisionObject;
class IThink_GL_Stream;

// The data of the manager's object (GLManager.cpp)
struct GLManagerData : public ScriptedObjectData {
    /* 0x78 */ const char* m_lineName;       // the hook object copied for each pick-up
    /* 0x7C */ float m_streamClashAngle;     // degrees from head-on at which goo streams bounce
    // The level's two power-up objects (not read: the code has the names itself)
    /* 0x80 */ const char* m_forcePowerUpName;
    /* 0x84 */ const char* m_lengthPowerUpName;
    /* 0x88 */ Vector3 m_arenaCentre;
    /* 0x94 */ float m_arenaRadius;
    /* 0x98 */ float m_landHeight;           // how close to the floor a pinball counts as landed
};

// CreatePowerUp's types. Leftover: the level has the "PowerUpForce" and "PowerUpLength" objects, but
// no script makes or registers a power-up.
enum GL_PowerUpType {
    GL_POWERUP_FORCE = 1,
    GL_POWERUP_LENGTH = 2
};

// A falling pinball and its shadow (which may be an empty handle)
struct GL_PinballShadow {
    /* 0x00 */ GameObjectHandle m_pinball;
    /* 0x04 */ GameObjectHandle m_shadow;
};

// A node of the list of power-ups
struct GL_PowerUpNode {
    /* 0x00 */ GameObjectHandle m_object;
    /* 0x04 */ GL_PowerUpNode* m_prev;
    /* 0x08 */ GL_PowerUpNode* m_next;
};

// The list of power-ups in the arena
struct GL_PowerUpList {
    GL_PowerUpList() {
        m_last = 0;
        m_first = 0;
    }
    ~GL_PowerUpList() {
        for (GL_PowerUpNode* node = m_first; node != 0;) {
            GL_PowerUpNode* next = node->m_next;
            MemFree(node);
            node = next;
        }
        m_last = 0;
        m_first = 0;
    }
    // Adds a node at the end
    void Add(GameObjectHandle a_handle) {
        GL_PowerUpNode* node = new (MemAlloc(sizeof(GL_PowerUpNode), 0)) GL_PowerUpNode;
        node->m_object = a_handle;
        if (m_last == 0) {
            m_last = node;
            m_first = node;
            node->m_next = 0;
            node->m_prev = 0;
        } else {
            m_last->m_next = node;
            node->m_prev = m_last;
            node->m_next = 0;
            m_last = node;
        }
    }
    // Frees the node and moves a_node on to the one after it
    void Erase(GL_PowerUpNode*& a_node) {
        GL_PowerUpNode* node = a_node;
        if (node == 0) {
            return;
        }
        StepNode(a_node);
        if (node->m_prev != 0) {
            node->m_prev->m_next = node->m_next;
        }
        if (node->m_next != 0) {
            node->m_next->m_prev = node->m_prev;
        }
        if (m_first == node) {
            m_first = node->m_next;
        }
        if (m_last == node) {
            m_last = node->m_prev;
        }
        MemFree(node);
    }
    unsigned int GetCount() const {
        unsigned int count = 0;
        for (GL_PowerUpNode* node = m_first; node != 0; node = node->m_next) {
            count++;
        }
        return count;
    }

    /* 0x00 */ GL_PowerUpNode* m_first;
    /* 0x04 */ GL_PowerUpNode* m_last;
};

class IThink_GL_Manager : public IThink {
public:
    IThink_GL_Manager();
    virtual ~IThink_GL_Manager();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();

    float GetRadius() const { return m_arenaRadius; }
    // Whether the point is over the arena (height is ignored)
    bool IsInArena(const Vector3* a_position) const;
    // A rider's object and its goo stream (NULL if none)
    GameObject* GetRider(int a_index) const;
    IThink_GL_Stream* GetRiderStream(int a_index) const;
    // Counts the streams' steps; meant to call CollideStreams after the last one
    void CountStreamStep();
    // Bounces goo streams that meet nearly head-on
    void CollideStreams();
    GameObject* FindNearestPowerUp(const Vector3* a_position) const;
    // The nearest (or farthest) rider that can be targeted and that no computer player is after
    GameObject* FindRider(const Vector3* a_position, GameObjectHandle a_exclude, bool a_isFarthest) const;
    // Collects the collision objects of the riders that can be hit
    void CollectRiderColliders(Array<CollisionObject*>* a_colliders, GameObjectHandle a_exclude) const;
    void AddRider(GameObject* a_rider);
    // Makes a hook that picks a_object (a rider or a pinball) up
    bool RequestLinePickup(GameObjectHandle a_object);
    // a_type is a GL_PowerUpType
    bool CreatePowerUp(const Vector3* a_position, int a_type);
    // Sends each power-up its OnClearPowerup
    void ClearAllPowerUps();
    void DestroyByHandle(GameObjectHandle a_handle);
    // Grows and darkens the shadow as the pinball falls to it (false if either is gone)
    bool UpdateShadow(GameObjectHandle a_pinball, GameObjectHandle a_shadow);
    // Sends OnLand to pinballs as they land, and signals once all are still
    void UpdateSettling(float a_dt);

    /* 0x28 */ Array<GameObjectHandle> m_riders;
    /* 0x38 */ GL_PowerUpList m_powerUps;
    /* 0x40 */ Array<GameObjectHandle> m_pinballs;
    /* 0x50 */ Array<GameObjectHandle> m_shadows;  // one per pinball, in the same order
    /* 0x60 */ Array<GL_PinballShadow> m_pinballShadows;
    /* 0x70 */ const char* m_lineName;
    /* 0x74 */ float m_streamClashAngle;  // in radians
    /* 0x78 */ int m_streamStepCount;
    /* 0x7C */ Vector3 m_arenaCentre;
    /* 0x88 */ float m_arenaRadius;
    /* 0x8C */ float m_landHeight;
    /* 0x90 */ float m_liftHeight;  // signals once no pinball is below it (-FLT_MAX: not waiting)
    /* 0x94 */ bool m_isClearingPowerUps;
    /* 0x95 */ bool m_isSettling;
    /* 0x96 */ bool m_isLiftingPinballs;
    /* 0x98 */ Signal m_pinballsLiftedSignal;
    /* 0xA8 */ Signal m_powerUpsClearedSignal;
    /* 0xB8 */ Signal m_pinballsSettledSignal;
};

IThink_GL_Manager* CreateIThink_GL_Manager(GameObject* a_object, GLManagerData* a_data);

// 0x8014DA58
inline IThink_GL_Manager* ConstructIThink_GL_Manager(IThink_GL_Manager* a_memory) {
    return new (a_memory) IThink_GL_Manager;
}

// Sweeps one moving sphere against another: a_fraction0 and a_fraction1 are how far along their
// moves they meet. Returns 0 if both are within 0 to 1, 1 if not, 2 if they don't touch
int GL_SweepSpheres(const Vector3Inline* a_start0, const Vector3Inline* a_move0, const Vector3Inline* a_start1,
                    const Vector3Inline* a_move1, float* a_fraction0, float* a_fraction1, float a_radius0,
                    float a_radius1);

// The point above (at most 25) the given one where it reaches the camera view's plane
Vector3 GL_GetPointOnViewPlane(const Vector3& a_position);

void BindGLManagerLib(gmMachine* a_machine);

#endif
