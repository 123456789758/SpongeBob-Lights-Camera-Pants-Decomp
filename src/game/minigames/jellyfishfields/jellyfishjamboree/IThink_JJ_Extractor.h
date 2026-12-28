#ifndef GAME_ITHINK_JJ_EXTRACTOR_H
#define GAME_ITHINK_JJ_EXTRACTOR_H

#include "engine/objects/GameObject.h"
#include "engine/animation/AnimControllerEntry.h"
#include "game/system/CallScriptFunction.h"
#include "gmCallScript.h"

// Jellyfish Jamboree: The think part of an extractor, the machine that catches jellyfish and
// squeezes them for jelly (IThink_JJ_Extractor.cpp).
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.

class JJExtractor;
struct ObjectData;

// What an extractor is doing
enum JJ_ExtractorState {
    JJ_EXTRACTOR_IDLE,
    JJ_EXTRACTOR_CATCHING,
    JJ_EXTRACTOR_SQUEEZING,
    JJ_EXTRACTOR_RELEASING
};

// Its animations
enum JJ_ExtractorAnim {
    JJ_EXTRACTOR_ANIM_IDLE,
    JJ_EXTRACTOR_ANIM_GRAB,
    JJ_EXTRACTOR_ANIM_RELEASE,
    JJ_EXTRACTOR_ANIM_SQUEEZE,
    JJ_EXTRACTOR_ANIM_COUNT
};

// The extractor travels along its path, turns its arm to a jellyfish that's coming, grabs it,
// turns it to the jar, squeezes it and lets it go
class IThink_JJ_Extractor : public IThink {
public:
    IThink_JJ_Extractor();
    virtual ~IThink_JJ_Extractor();
    virtual void Release();
    // Gives the model its animation controller
    virtual bool Activate();
    virtual void Deactivate();
    virtual void Update(float a_deltaTime);

    // Where the extractor will be after a_time, or that far plus most of its range
    Vector3 GetPositionIn(float a_time, bool a_addReach);
    // Takes a jellyfish that has docked
    bool TakeJellyfish(GameObject* a_jellyfish);
    void SetState(int a_state, bool a_force);
    void StepSqueezing(float a_deltaTime);
    // Turns the arm towards m_targetDirection
    void TurnArm(float a_deltaTime);
    // Lets the held jellyfish go
    void ReleaseJellyfish();
    // Starts squeezing if it holds a jellyfish
    void StepIdle(float a_deltaTime);
    void MoveAlongPath(float a_deltaTime);
    // Picks the nearest launched jellyfish to deal with
    void PickJellyfish();
    // Whether the arm, turning now, would meet the jellyfish
    bool WouldMeet(GameObject* a_jellyfish) const;
    void ReturnToIdle();
    // Turns the arm to where the jellyfish will be, and starts the grab when it's about to pass
    void TrackJellyfish(GameObject* a_jellyfish);
    // Aims the arm at the angle (in radians), within the turn's limits
    void FaceAngle(float a_angle);
    // Starts drawing a jellyfish in
    void GrabJellyfish(GameObject* a_jellyfish);
    // Where the arm's end is at the arm's current angle
    Vector3 GetGrabPosition();
    // Whether a jellyfish not behind it (in z) is within the range
    bool IsInRange(GameObject* a_jellyfish, float a_rangeSq);
    float GetRangeSq();
    float GetRange() const;
    // Reads its values from its script
    void ReadProperties();
    // Measures where the hand is at the grab's pose
    void MeasureHand();
    void UpdateAnimations(float a_deltaTime);
    // Plays the grab (true once it has reached the grab's pose)
    bool StepGrabAnim(float a_deltaTime);
    float GetGrabPhase();
    float GetPreEmptiveGrabProgress() const;
    // Keeps the held jellyfish in the hand
    void CarryJellyfish();
    // Where the right hand's bone is
    Vector3 GetHandPosition();
    // Its object
    JJExtractor* GetExtractor();

    /* 0x028 */ AnimControllerEntry m_anims[JJ_EXTRACTOR_ANIM_COUNT];
    /* 0x0E8 */ AnimController m_animController;
    /* 0x1C0 */ int m_state;  // a JJ_ExtractorState
    /* 0x1C4 */ float unk1C4;  // set to 0, never read
    /* 0x1C8 */ float m_squeezedTime;  // how long it's been squeezing
    /* 0x1CC */ Array<GameObjectHandle> m_heldJellyfish;
    /* 0x1DC */ bool m_isReleaseAnimStarted;
    /* 0x1DD */ bool m_isGrabbing;  // the grab should play this frame
    /* 0x1DE */ bool m_isGrabEndStarted;  // the rest of the grab, past its pose, has started
    /* 0x1E0 */ Vector3 m_targetDirection;  // where the arm is turning to (zero if nowhere)
    /* 0x1EC */ float m_turnSpeed;  // degrees a second
    /* 0x1F0 */ bool m_isAtJar;  // the arm has been turned to the jar
    /* 0x1F1 */ bool m_hasSqueezed;  // the squeeze has begun
    /* 0x1F2 */ bool m_mustFinishGrab;  // the grab has to reach its pose first
    /* 0x1F4 */ float m_pathFactor;  // where it is on its path
    /* 0x1F8 */ float m_pathSpeed;  // factor a second
    /* 0x1FC */ float m_pathLoop;  // the factor it wraps at
    /* 0x200 */ bool m_scriptedState;  // held still while a script moves the players
    /* 0x204 */ Vector3 m_handOffset;  // from the extractor to the hand, at angle zero
    /* 0x210 */ bool m_hasHandOffset;  // whether it's been measured
    /* 0x214 */ float m_armLength;  // the hand's flat distance from the extractor
    // Read from the script. m_jamCapacity and m_playerRange are never used.
    /* 0x218 */ float m_jamCapacity;
    /* 0x21C */ float m_idleReturnTurnSpeed;
    /* 0x220 */ float m_grabJellyfishTurnSpeed;
    /* 0x224 */ float m_minTurnAngle;  // the arm's limits, in degrees
    /* 0x228 */ float m_maxTurnAngle;
    /* 0x22C */ float m_playerRange;
    /* 0x230 */ float m_jellyfishRange;  // how near it takes jellyfish
    /* 0x234 */ float m_squeezeTime;
    /* 0x238 */ float m_dockingReturnTurnSpeed;  // the turn speed back to the jar
    /* 0x23C */ float m_preEmptiveGrabAnimProgress;  // the part of the grab played before contact
};

// Makes the extractor's think part for a_object
IThink* CreateIThink_JJ_Extractor(GameObject* a_object, ObjectData* a_data);

// 0x8017EE1C
// Calls a script function of the object with a jellyfish
inline void JJ_CallScriptWithJellyfish(const GameObject* a_object, const char* a_name, const GameObject* a_jellyfish) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamUser(a_jellyfish->m_script->GetUserObject());
        gmCallScript::End();
    }
}

// 0x8017F09C
// Calls a script function of the object with a jellyfish's size
inline void JJ_CallScriptWithSize(const GameObject* a_object, const char* a_name, const int& a_size) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamInt(a_size);
        gmCallScript::End();
    }
}

#endif
