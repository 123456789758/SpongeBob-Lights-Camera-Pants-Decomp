#ifndef GAME_ITHINK_GL_STREAM_H
#define GAME_ITHINK_GL_STREAM_H

#include "engine/EngineTypes.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"
#include "game/objects/IThink_AnimControl.h"

// Goo-ladiators: the goo stream's think part. It stretches out of the launcher, hits or pushes what
// it touches, and pulls back.
// The file name is made up (the original's isn't known). The names are made up; unknown things
// keep their address names.

class Curve;

enum GL_StreamState {
    GL_STREAM_IDLE,
    GL_STREAM_EXTENDING,
    GL_STREAM_HOLDING,
    GL_STREAM_RETRACTING
};

enum GL_StreamAnim {
    GL_STREAM_ANIM_EXTEND,
    GL_STREAM_ANIM_RETRACT,
    GL_STREAM_ANIM_COUNT
};

// The curves of GLStreamData, in order: over the push and over the hit
enum GL_StreamCurve {
    GL_STREAM_CURVE_PUSH,
    GL_STREAM_CURVE_HIT,
    GL_STREAM_CURVE_COUNT
};

struct GLStreamData : public ScriptedObjectData {
    /* 0x78 */ const char* m_animSetName;
    /* 0x7C */ const char* m_streamName;
    /* 0x80 */ float m_extendSpeed;
    /* 0x84 */ float m_tipMargin;  // how much behind its move still counts as the tip
    /* 0x88 */ float m_radius;
    /* 0x8C */ const char* m_tipBoneName;
    /* 0x90 */ float m_pushStrength;
    /* 0x94 */ float m_minHitFactor;  // the least share of the speed a hit gives
    /* 0x98 */ float m_bounce;        // when two streams meet
    /* 0x9C */ float m_touchPush;     // added when it only touches a rider
    /* 0xA0 */ float unkA0;           // only copied to unk1E4
    /* 0xA4 */ float unkA4;           // only copied to unk1E8
    /* 0xA8 */ float unkA8;           // only copied to unk1EC
    /* 0xAC */ float unkAC;           // only copied to unk1F0
    /* 0xB0 */ float unkB0;           // only copied to unk1F4
    /* 0xB4 */ float unkB4;           // only copied to unk1F8
    /* 0xB8 */ float unkB8;           // only copied to unk1FC
    /* 0xBC */ float unkBC;           // only copied to unk200
    /* 0xC0 */ float unkC0;           // only copied to unk204
    /* 0xC4 */ const char* m_curveNames[GL_STREAM_CURVE_COUNT];
};

// A point or vector on the floor (x and z)
struct GL_FloorVector {
    GL_FloorVector() {}
    GL_FloorVector(float a_x, float a_z) {
        x = a_x;
        z = a_z;
    }

    GL_FloorVector operator-() const { return GL_FloorVector(-x, -z); }
    GL_FloorVector operator+(const GL_FloorVector& a_other) const {
        return GL_FloorVector(x + a_other.x, z + a_other.z);
    }
    GL_FloorVector operator-(const GL_FloorVector& a_other) const {
        return GL_FloorVector(x - a_other.x, z - a_other.z);
    }
    GL_FloorVector operator*(float a_scale) const {
        return GL_FloorVector(x * a_scale, z * a_scale);
    }
    GL_FloorVector& operator+=(const GL_FloorVector& a_other) {
        x += a_other.x;
        z += a_other.z;
        return *this;
    }
    GL_FloorVector& operator*=(float a_scale) {
        x *= a_scale;
        z *= a_scale;
        return *this;
    }
    float LengthSquared() const { return x * x + z * z; }

    /* 0x00 */ float x;
    /* 0x04 */ float z;
};

class IThink_GL_Stream : public IThink_AnimControl {
public:
    IThink_GL_Stream();
    virtual ~IThink_GL_Stream();
    // Does nothing: the rider's think part calls UpdateStream()
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();

    // Extending or holding
    bool IsOut();
    bool IsActive();
    // a_colour is not used
    void Fire(float a_length, float a_charge, float a_strength, int a_colour, bool a_isInstant);
    void RestartAnims();
    // Hits or pushes what it touches; a_hit gets what that was
    void CheckHits(GameObjectHandle* a_hit);
    // Whether the point a_fraction of the way along a_along is near the tip
    bool IsNearTip(const Vector3Inline* a_along, float a_fraction);
    // Pulls back, from a_fraction of where it got to
    void Retract(float a_fraction);
    // GetSegment() on the floor
    void GetFloorSegment(GL_FloorVector* a_start, GL_FloorVector* a_along);
    // The base, and the way from it to the tip
    void GetSegment(Vector3Inline* a_start, Vector3Inline* a_along);
    // The tip bone's position; false (and the object's) if there's no bone
    bool GetTipPosition(Vector3Inline* a_position);
    // How fast the base is moving
    void UpdateBaseSpeed(float a_dt);
    void UpdateStream(float a_dt);
    float GetExtendDuration();
    // Moves an animation on by a_step, to at most a_limit, and returns where it got to
    float AdvanceAnimation(int a_anim, float a_step, float a_limit);
    // How far the goo gets when fired with a_length
    float GetReach(float a_length);
    // The push of the goo on the floor, a_fraction of the way along it
    GL_FloorVector GetPush(float a_fraction);
    // Stretches it out fully once to see how far that is
    void MeasureReach();
    Vector3Inline GetBasePosition();
    // A curve's value at a_time; a_isHalved moves -1..1 to 0..1
    float GetCurveValue(int a_curve, bool a_isHalved, float a_time);

    void SetRider(GameObjectHandle a_rider) { m_rider = a_rider; }
    float GetCharge() const { return m_charge; }
    float GetBaseSpeed() const { return m_baseSpeed; }
    GameObject* GetOwnerObject() const { return IComponent::m_owner; }

    /* 0x1A0 */ float m_tipStep;  // how far the tip moved last step
    /* 0x1A4 */ float m_baseSpeed;
    /* 0x1A8 */ Vector3Inline m_tipPosition;
    /* 0x1B4 */ Vector3Inline m_basePosition;
    /* 0x1C0 */ int m_state;  // GL_StreamState
    /* 0x1C4 */ float m_length;
    /* 0x1C8 */ float m_charge;    // 0 to 1
    /* 0x1CC */ float m_strength;  // the launcher's force
    /* 0x1D0 */ const char* m_tipBoneName;
    /* 0x1D4 */ int m_tipBoneId;
    /* 0x1D8 */ float m_extendSpeed;
    /* 0x1DC */ bool m_isInstant;  // gets all the way out in one step
    /* 0x1E0 */ float m_fullReach;
    /* 0x1E4 */ float unk1E4;      // loaded from the level, never read
    /* 0x1E8 */ float unk1E8;      // loaded from the level, never read
    /* 0x1EC */ float unk1EC;      // loaded from the level, never read
    /* 0x1F0 */ float unk1F0;      // loaded from the level, never read
    /* 0x1F4 */ float unk1F4;      // loaded from the level, never read
    /* 0x1F8 */ float unk1F8;      // loaded from the level, never read
    /* 0x1FC */ float unk1FC;      // loaded from the level, never read
    /* 0x200 */ float unk200;      // loaded from the level, never read
    /* 0x204 */ float unk204;      // loaded from the level, never read
    /* 0x208 */ float m_holdTime;
    /* 0x20C */ GameObjectHandle m_rider;
    /* 0x210 */ GameObjectHandle m_lastHit;
    /* 0x214 */ float m_tipMargin;
    /* 0x218 */ float m_radius;
    /* 0x21C */ float m_pushStrength;
    /* 0x220 */ float m_minHitFactor;
    /* 0x224 */ float m_bounce;
    /* 0x228 */ float m_touchPush;
    /* 0x22C */ Curve* m_curves[GL_STREAM_CURVE_COUNT];
};

IThink_GL_Stream* CreateIThink_GL_Stream(GameObject* a_object, GLStreamData* a_data);

#endif
