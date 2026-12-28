#ifndef GAME_ITHINK_PATROL_H
#define GAME_ITHINK_PATROL_H

// The file name is made up (the original's isn't known).
// IThink_Patrol, the goalie's behaviour part: it stands, or patrols a named waypoint grid, and
// steers round obstacles. The property, state and animation names are real; the others are made up.

#include "engine/objects/ScriptedObject.h"
#include "engine/objects/parts/IMove.h"
#include "engine/animation/AnimControllerEntry.h"
#include <string.h>

class gmMachine;

class IMoveBiPed;

// One of the directions it casts beams in
struct PatrolDirection {
    PatrolDirection();
    void SetDirection(Vector3 a_dir) { m_direction = a_dir; }

    /* 0x00 */ Vector3 m_direction;
    /* 0x0C */ float m_dot;  // with the way to the target
    /* 0x10 */ float m_clearDistance;
    /* 0x14 */ bool m_isClear;
};

// The object's data
struct PatrolData : public ScriptedObjectData {
    /* 0x78 */ const char* m_animSetName;
    /* 0x7C */ const char* m_gridName;
    /* 0x80 */ float m_avoidRange;
    /* 0x84 */ float m_beamRadius;
};

// A name kept in place. The class's form is a guess: it makes the constructor match
struct PatrolGridName {
    PatrolGridName(const char* a_name = 0) { Set(a_name); }
    void Set(const char* a_name) {
        if (a_name != 0) {
            strcpy(m_chars, a_name);
        } else {
            Clear();
        }
    }
    void Clear() { m_chars[0] = 0; }

    /* 0x00 */ char m_chars[0x80];
};

class IThink_Patrol : public IThink {
public:
    // Named after the SetState values
    enum { STATE_NORMAL, STATE_PATROL };
    // Named after the animations' names
    enum { ANIM_IDLE, ANIM_WALK, ANIM_RUN, ANIM_TURN, ANIM_COUNT };

    IThink_Patrol();
    virtual ~IThink_Patrol();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual int SetProperty(const char* a_name, const char* a_value);
    virtual void Release();
    virtual void Deactivate();

    void SetState(int a_state);
    void AvoidAhead();
    void UpdatePatrol();
    void UpdateAnimations();
    // Undoes SteerAroundWalls' target
    void RestoreTarget(IMoveBiPed* a_mover);
    void SteerAroundWalls(IMoveBiPed* a_mover);
    void LayOutDirections();
    static void NameAnimations(void* a_user);

    /* 0x28 */ int m_state;  // STATE_*
    /* 0x2C */ PatrolGridName m_gridName;
    /* 0xAC */ Vector3 m_target;
    /* 0xB8 */ Vector3 m_savedTarget;  // from before it turned away
    /* 0xC4 */ int m_waypoint;
    /* 0xC8 */ bool m_isTurnedAway;
    /* 0xCC */ float m_avoidRange;
    /* 0xD0 */ float m_beamRadius;
    /* 0xD4 */ AnimController m_animController;
    /* 0x1AC */ PatrolDirection m_directions[16];
    /* 0x32C */ Vector3 m_steerSavedTarget;  // from before it was steered
    /* 0x338 */ bool m_isSteering;
    /* 0x33C */ AnimControllerEntry m_anims[ANIM_COUNT];
};

IThink* CreateIThink_Patrol(GameObject* a_object, ObjectData* a_data);
#endif
