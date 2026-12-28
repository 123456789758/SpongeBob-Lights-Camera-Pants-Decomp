#ifndef ENGINE_IMOVEFRAME_H
#define ENGINE_IMOVEFRAME_H

#include "engine/objects/parts/IMove.h"
#include "engine/math/Quaternion.h"
#include "engine/math/MatrixHelpers.h"
#include <math.h>

// The file name is made up (the original's isn't known).
// The movement part that follows key frames (IMoveFrame.cpp), and matrix helpers. The names are
// made up; unknown things keep their address names.

class gmMachine;

extern "C" {
// Makes a matrix from a unit quaternion
void MatrixFromQuat(RwMatrixTag* a_matrix, const RtQuat* a_quat);
}

// Copies a matrix member by member
inline void CopyMatrix(RwMatrixTag& a_to, const RwMatrixTag& a_from) {
    a_to.right = a_from.right;
    a_to.flags = a_from.flags;
    a_to.up = a_from.up;
    a_to.pad1 = a_from.pad1;
    a_to.at = a_from.at;
    a_to.pad2 = a_from.pad2;
    a_to.pos = a_from.pos;
    a_to.pad3 = a_from.pad3;
}

// A key frame as the data gives it
struct IMoveFrameKeyData {
    /* 0x00 */ RwV3d m_position;
    /* 0x0C */ RtQuat m_rotation;
    /* 0x1C */ RwV3d m_scale;
};

struct IMoveFrameKey : public IMoveFrameKeyData {
    /* 0x28 */ float m_distance;  // how far along the path
};

// The movement part that follows key frames (kind 2)
class IMoveFrame : public IMove {
public:
    IMoveFrame();
    // 0x8003CA74
    virtual ~IMoveFrame() {}
    virtual void Update(float a_dt);
    virtual void Release();
    // 0x8003CA5C
    virtual int GetType() { return 2; }
    // 0x8003CA64
    // Speed
    virtual float GetSpeed() { return m_speed; }
    // 0x8003CA20
    virtual void SetSpeed(float a_speed) { m_speed = a_speed; }
    // 0x8003CA28
    // Put it at a key, or at a point along the path (0-1)
    virtual void SetFrame(int a_key) { m_distance = m_targetDistance = m_keys[a_key].m_distance; }
    virtual void SetFactor(float a_factor);
    // Sends it to a point along the path
    virtual void GotoFactor(float a_factor);
    // 0x8003CA18
    // How long it waits at each key
    virtual void SetWaitTime(float a_time) { m_waitTime = a_time; }
    virtual void SetKeys(IMoveFrameKeyData* a_keys, int a_count);
    // 0x8003CA6C
    // Whether it's going somewhere (rather than running along)
    virtual bool IsGoing() { return m_isGoing; }
    virtual void SetGoing(bool a_isGoing);
    // 0x8003CA44
    // Sends it to a key
    virtual void Goto(int a_key) { m_targetDistance = m_keys[a_key].m_distance; }
    // 0x8003C9E4
    // How much it eases in and out between keys
    virtual void SetEase(float a_ease) { m_ease = a_ease; }
    // 0x8003C9EC
    // How fast it turns (degrees for each unit along the path)
    virtual void SetRotSpeed(float a_degrees) {
        m_rotSpeed = 0.017453292f * a_degrees;
        RecalculateLengths();
    }

    // Moves all the keys so that the first is at the matrix
    void MoveKeys(const RwMatrixTag* a_matrix);
    // Counts in the next key, adding to the lengths
    void AddKey(IMoveFrameKey* a_key);
    void RecalculateLengths();

    /* 0x80 */ float unk80;           // set to 0, never read
    /* 0x84 */ float m_waitTime;
    /* 0x88 */ float m_waitLeft;
    /* 0x8C */ int m_keyCount;
    /* 0x90 */ float m_speed;
    /* 0x94 */ float m_ease;
    /* 0x98 */ float m_distance;      // how far along the path it is
    /* 0x9C */ float m_length;        // from the first key to the last
    /* 0xA0 */ float m_returnLength;  // from the last key back to the first
    /* 0xA4 */ float m_rotSpeed;
    /* 0xA8 */ bool m_isGoing;
    /* 0xA9 */ bool m_hasSignalledDone;
    /* 0xAC */ float m_targetDistance;
    /* 0xB0 */ float m_acceleration;
    /* 0xB4 */ float m_deceleration;
    /* 0xB8 */ float m_currentSpeed;
    /* 0xBC */ float m_bounce;
    /* 0xC0 */ int m_bouncesLeft;
    /* 0xC4 */ bool m_isPlaced;
    /* 0xC8 */ IMoveFrameKey* m_keys;
};

void BindIMoveFrameLib(gmMachine* a_machine, int a_type);

#endif
