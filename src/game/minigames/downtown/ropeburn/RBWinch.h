#ifndef GAME_RBWINCH_H
#define GAME_RBWINCH_H

#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"
#include "game/system/GameObjectType.h"

// Rope Burn: the winch object, and angle and rotation helpers that other files use too.
// The file name is made up (the original's isn't known). The names are made up; unknown things
// keep their address names.

// The heading of (a_dirX, a_dirY), from 0 to 2 pi
float GetHeading2D(float a_dirX, float a_dirY);
// The turn from one direction to another, from -pi to pi
float GetTurnAngle2D(float a_fromX, float a_fromY, float a_toX, float a_toY);
// Turn a_vector by a_angle about the x, y or z axis
void RotateVectorAboutX(Vector3* a_out, const Vector3* a_vector, float a_angle);
void RotateVectorAboutY(Vector3* a_out, const Vector3* a_vector, float a_angle);
void RotateVectorAboutZ(Vector3* a_out, const Vector3* a_vector, float a_angle);

// The heading from a_from to a_to
inline float HeadingTowards(const Vector3& a_from, const Vector3& a_to) {
    return GetHeading2D(a_to.x - a_from.x, a_to.z - a_from.z);
}

// a_vector turned by a_angle about the y axis, the result written a member at a time
inline void RotateY(Vector3* a_out, const Vector3& a_vector, float a_angle) {
    Vector3 turned;
    RotateVectorAboutY(&turned, &a_vector, a_angle);
    a_out->x = turned.x;
    a_out->y = turned.y;
    a_out->z = turned.z;
}

// What a winch object is made from
struct RBWinchData : public ScriptedObjectData {
    /* 0x78 */ float m_ropeLength;
    /* 0x7C */ const char* m_effectName;
    /* 0x80 */ float m_topSpeed;
    /* 0x84 */ float m_acceleration;
    /* 0x88 */ float m_winchRadius;
    /* 0x8C */ float m_swayAmount;
    /* 0x90 */ float m_swaySpeed;
    /* 0x94 */ float m_ropeOffset;
};

// A winch object, whose think part is the rope (IThink_RB_Winch)
class RBWinch : public ScriptedObject {
public:
    RBWinch(const GameObjectHandle& a_handle);
    virtual ~RBWinch();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x8018D6AC
    virtual unsigned int GetType() { return GOT_RB_WINCH; }
};

#endif
