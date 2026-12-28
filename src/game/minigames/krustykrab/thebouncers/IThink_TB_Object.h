#ifndef GAME_ITHINK_TB_OBJECT_H
#define GAME_ITHINK_TB_OBJECT_H

#include "engine/physics/Transform.h"
#include "engine/animation/AnimControllerEntry.h"
#include "game/minigames/bonus/tetheredandweathered/FSM.h"
#include "game/minigames/krustykrab/thebouncers/TBObject.h"

class TBObjectManager;
class IThink_TB_ObjectManager;
class IThink_TB_TeamManager;

// The Bouncers: A thrown package's think part: it flies from square to square while its player bounces
// it on, then into the storeroom (the finish), or falls to the floor. IThink_TB_Object.cpp.
// IThink_TB_Object is real (its state table's name), as are the state names; the other names are
// made up.

// The package's animations
enum {
    TB_ITEM_ANIM_IDLE,
    TB_ITEM_ANIM_FALL,
    TB_ITEM_ANIM_FALL_END,
    TB_ITEM_ANIM_COUNT
};

class IThink_TB_Object : public IThink, public FSM {  // real (string)
public:
    IThink_TB_Object();
    virtual ~IThink_TB_Object();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();

    FSM& GetMachine() { return *this; }
    TBObject* GetItem() const {
        return static_cast<TBObject*>(IComponent::m_owner);
    }
    // NULL if the object manager's gone
    IThink_TB_ObjectManager* GetObjectManager();
    IThink_TB_TeamManager* GetTeamManager();
    Transform GetWorldTransform() const;
    Vector3 GetPos() const;
    Vector3 GetHalfExtents() const;
    void MoveTo(const Vector3& a_pos);
    // The bounce data of the leg it's on
    const TBObjectBounce* GetBounce();

    TBObjectManager* GetObjectManagerObject();
    // Throws a package of a kind from a_from to the first square
    void Throw(Vector3 a_from, int a_kind);
    void SetObjectManager(const GameObjectHandle& a_objectManager);
    // How much of the way to its square it has covered, 0 to 1 (0 if it isn't going to one)
    float GetProgress();
    void StartLeg(float a_duration, float a_height, const Vector3& a_from,
                  const Vector3& a_to, const Vector3& a_spin);
    // Moves it on; returns the part of the leg gone by, 0 to 1. a_isEaseOut slows the spin at the end
    float UpdateLeg(float a_dt, bool a_isEaseOut);
    // Each angle brought between 0 and a full turn
    Vector3 WrapAngles(const Vector3& a_angles);
    // From one angle toward another the short way
    float LerpAngle(float a_from, float a_to, float a_weight);
    float NearestHalfTurn(float a_angle);
    // 0 at both ends, 1 halfway
    float GetArc(float a_fraction);
    // In the second half of its way and still above the catch height
    bool IsInHittingZone();
    bool CanStillBeHit();
    // From the start of a leg down to the catch height: the first leg, and the middle ones
    float GetFirstCatchTime();
    float GetMiddleCatchTime();
    // What's left of that for the current leg
    float GetTimeToCatch();
    void SetFrozen(bool a_isFrozen);
    void CalcTimes();
    // The part of a leg (0 to 1) at which the arc is at the height a_targetY
    float FindArcFraction(float a_arcHeight, float a_targetY, const Vector3& a_from, const Vector3& a_way);
    // Where it lands on the tray over square a_square
    Vector3 GetLandingPos(int a_square);
    float GetCatchHeight();

    // The states: entering and updating each
    void EnterBounceToHittingZone();
    void StepBounceToHittingZone(float a_dt);
    void EnterHittingZone();
    void StepHittingZone(float a_dt);
    void EnterFallToGroundFromTray();
    void StepFallToGroundFromTray(float a_dt);
    void EnterFallToGroundPastTrayHeight();
    void StepFallToGroundPastTrayHeight(float a_dt);
    void EnterFinalBounce();
    void StepFinalBounce(float a_dt);
    void EnterFadeOut();
    void StepFadeOut(float a_dt);

    /* 0x44 */ AnimController m_animController;
    /* 0x11C */ AnimControllerEntry m_anims[TB_ITEM_ANIM_COUNT];
    /* 0x1AC */ GameObjectHandle m_objectManager;
    // The current leg
    /* 0x1B0 */ Vector3 m_from;
    /* 0x1BC */ Vector3 m_to;
    /* 0x1C8 */ Vector3 m_pos;     // on the straight line between them
    /* 0x1D4 */ float m_arc;       // height above the line
    /* 0x1D8 */ float m_duration;
    /* 0x1DC */ float m_time;      // gone by
    /* 0x1E0 */ float m_height;    // the arc's greatest height
    /* 0x1E4 */ Vector3 m_spin;    // full turns made over the leg
    /* 0x1F0 */ Vector3 m_startAngles;
    /* 0x1FC */ Vector3 m_angles;
    /* 0x208 */ int m_square;   // the square it's flying to (-1 before the first)
    /* 0x20C */ bool m_isPastCatchHeight;  // went by with no player under it
    /* 0x210 */ int m_kind;   // barrel, sack or box (never read)
    /* 0x214 */ bool m_areTimesKnown;  // the flight times below
    /* 0x218 */ float m_firstFlightTime;
    /* 0x21C */ float m_lastFlightTime;
    /* 0x220 */ float m_middleFlightTime;
    /* 0x224 */ float m_firstCatchTime;
    /* 0x228 */ float m_middleCatchTime;
    /* 0x22C */ bool m_isFrozen;
    /* 0x22D */ bool unk22D;  // set to false, never read
};

IThink* CreateIThink_TB_Object(GameObject* a_object, ObjectData* a_data);
// The animation controller's setup callback; a_think is the IThink_TB_Object
void SetUpItemAnimations(void* a_think);

#endif
