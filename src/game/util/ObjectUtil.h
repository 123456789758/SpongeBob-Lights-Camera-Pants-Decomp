#ifndef GAME_OBJECTUTIL_H
#define GAME_OBJECTUTIL_H

#include "engine/world/World.h"
#include "engine/util/SharedString.h"
#include "engine/objects/GameObject.h"
#include "engine/text/TextRenderer.h"

// The file name is made up (the original's isn't known).
// Helpers on game objects (ObjectUtil.cpp), and a tracker of the object in a place
// (OccupantTracker.cpp). The names are made up.

struct RwFrame;
struct CollisionContact;
struct CollisionObject;
class SoundInstance;
class IThink;

// An event of an animation
struct AnimEventView {
    /* 0x00 */ float m_time;
    /* 0x04 */ String m_name;
};

// The animation's data (only the events)
struct AnimDataView {
    /* 0x00 */ char m_clipData[0x2C];  // AnimClip up to its events
    /* 0x2C */ Array<AnimEventView> m_events;
};

// An AnimControllerEntry, seen as what finds its animation's events
struct AnimEventLookup {
    // Whether an event's name starts with a_name; its time is put in a_out
    bool FindEventTime(const String& a_name, float* a_out) const;

    /* 0x00 */ AnimDataView* m_data;
};

// Follows one object at a time: whether it just came or left, and how long it has been there
class OccupantTracker {
public:
    OccupantTracker();
    virtual ~OccupantTracker();

    GameObject* GetOccupant() const;
    // Whether it has an object, has just got one, and has just lost one
    bool HasOccupant();
    bool HasArrived();
    bool HasLeft();
    // Resets everything, or only the time
    void Reset();
    void ResetTime();
    // Call with an object that's there (a_on) or has left; false if it has another one
    bool Track(GameObject* a_object, float a_dt, bool a_on);
    // Whether it has an object and its time is past a_time
    bool HasBeenInLongerThan(float a_time);
    GameObjectHandle GetHandle() const { return m_handle; }
    Vector3& GetWayOut() { return *reinterpret_cast<Vector3*>(&m_wayOutX); }

    /* 0x04 */ float m_time;  // how long it has had its object
    /* 0x08 */ GameObjectHandle m_handle;
    /* 0x0C */ bool m_hasLeft;
    /* 0x0D */ bool m_hasArrived;
    /* 0x0E */ bool m_isFlung;   // a whirlpool has flung it out
    /* 0x0F */ bool m_isNearCentre;   // near a whirlpool's centre (the time counts up)
    /* 0x10 */ bool m_isExitClear;  // the way out was found to be clear
    // The way a whirlpool flings it out
    /* 0x14 */ float m_wayOutX;
    /* 0x18 */ float m_wayOutY;
    /* 0x1C */ float m_wayOutZ;
};

// The floor's height under a point of the object's room (a_default if there's none)
float GetFloorHeight(GameObject* a_object, float a_posX, float a_posZ, float a_default);
bool FindFloorHeight(const GameObject* a_object, float* a_height, float a_posX, float a_posZ);
// A colour from a vector of 0 to 1 components, plus alpha
RwRGBA VectorToColor(const Vector3* a_color, unsigned char a_alpha);
// Makes an object from the named data, in a_object's room
GameObject* CreateObjectInRoom(GameObject* a_object, const char* a_name, bool a_children);
// Finds the frame's deepest child
RwFrame* FindDeepestFrame(RwFrame* a_frame, void* a_data);
// The bone under the named frame of the object's model (-1 if none)
int FindBoneIdByFrameName(GameObject* a_object, const char* a_name);
// Adds the collision objects of every player object but a_skip that has collision on
void GetOtherPlayersCollisions(Array<CollisionObject*>* a_out, GameObjectHandle a_skip);
// Whether the object's box overlaps another object's, with the way to it and its handle
bool FindOverlappingObject(GameObjectHandle a_handle, Vector3* a_direction, unsigned int* a_other);
// The handle of the other object in a contact
GameObjectHandle GetOtherContactObject(const CollisionContact* a_contact, const GameObjectHandle* a_handle);
// Whether the object's box, a sphere at its bottom, or its box against the given masks is clear;
// else what it hits is put in a_hit
bool IsBoxClear(GameObject* a_object, Vector3* a_hit);
bool IsSphereClear(GameObject* a_object, Vector3* a_hit);
bool IsBoxClearOfMasks(GameObject* a_object, unsigned int a_groupMask, unsigned int a_mask5C, Vector3* a_hit);
// Starts and stops updating a part
void SetThinkUpdating(IThink* a_part, bool a_on);
String GetSoundName(const SoundInstance* a_sound);

#endif
