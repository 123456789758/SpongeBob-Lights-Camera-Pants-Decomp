#ifndef ENGINE_COLLISIONOBJECT_H
#define ENGINE_COLLISIONOBJECT_H

// The file name is made up (the original's isn't known).
// CollisionObject, the base of everything that collides: a box (center and half extents), group
// masks, the object it stands on, and virtual tests against points, segments and boxes.
// The names are made up; unknown things keep their address names.

#include "engine/EngineTypes.h"

struct RwStream;

class CollisionWorld;
// A trigger (CollisionTrigger.h)
class CollisionTrigger;
// A spatial index of objects (CollisionIndex.h)
class CollisionIndex;
// A polygon of a mesh (CollisionMeshData.h)
struct CollisionPolygon;

// Where a segment or sweep test hit something
struct CollisionHit {
    /* 0x00 */ Vector3 m_normal;
    /* 0x0C */ Vector3 m_point;
    /* 0x18 */ float m_fraction;  // how far along the segment (0-1)
    /* 0x1C */ int m_triangle;  // the mesh triangle hit (-1 for a box or sphere)
    /* 0x20 */ int unk20;       // set to 0, never read
    /* 0x24 */ struct CollisionObject* m_object;
};

// A touch an object collects each frame
struct CollisionContact {
    /* 0x00 */ CollisionHit m_hit;
    /* 0x28 */ struct CollisionObject* m_mover;  // the object that was moving
    /* 0x2C */ CollisionContact* m_next;         // the next contact
};

// The collision groups, one flag each: an object is in one of them, and has masks of the ones it
// stops and the ones it's touched by
enum CollisionObjectGroup {
    GROUP_NONE = 0,
    GROUP_LEVEL = 1 << 0,       // the zones' meshes
    GROUP_OBJECT = 1 << 1,      // scenery and other solid objects
    GROUP_PLAYER = 1 << 2,
    GROUP_UNK8 = 1 << 3,        // never used
    GROUP_UNK10 = 1 << 4,       // never used
    GROUP_UNK20 = 1 << 5,       // only cannonballs and an ingot are in it, never asked for
    GROUP_TRIGGER = 1 << 6,
    GROUP_UNK80 = 1 << 7,       // only a jellyfish is in it, never asked for
    GROUP_LEVEL_ONLY = 1 << 8,  // bodies only the level stops; the camera casts as one
    GROUP_UNK200 = 1 << 9,      // the watchlights are in it, nets stop it: its use isn't clear
    GROUP_ALL = -1              // every group, for queries
};

// What kind of shape an object is (m_kind)
enum CollisionObjectKind {
    KIND_SPHERE,
    KIND_BOX,
    KIND_STATIC_MESH,  // a mesh in world space
    KIND_MESH,         // a mesh placed by a transform
    KIND_TRIGGER,
    KIND_MOVING_MESH,
    KIND_BASE
};

// How the world moves an object (m_moveMode)
enum CollisionMoveMode {
    MOVE_FREE,    // straight there
    MOVE_STOP,    // stop at the first hit
    MOVE_BOUNCE,  // bounce off what it hits
    MOVE_SLIDE,   // slide along it
    MOVE_STEP     // slide, and step up onto low ledges
};

// What happened to an object in its last move (m_moveFlags)
enum CollisionMoveFlags {
    COLLISION_PUSHED = 1,         // moved by a moving mesh it wasn't riding
    COLLISION_HIT = 2,            // hit something
    COLLISION_STEPPED = 8,        // stepped up onto a ledge
    COLLISION_STARTED_INSIDE = 16  // was already touching something when it set off
};

// A collidable object. The link it starts with puts it in its ground's list of riders.
class CollisionObject : public ListLink {
public:
    // The size of the list of objects it ignores
    enum { MAX_IGNORED = 6 };

    CollisionObject();
    virtual ~CollisionObject();
    // Puts the object at a_position (only while it's in no world)
    virtual bool SetPosition(const Vector3* a_position);
    // Moves the object to a_position (only while it's in a world, which is told)
    virtual bool MoveTo(const Vector3* a_position);
    // The box covering the object and the way it's moving
    virtual void GetSweptBounds(Vector3* a_center, Vector3* a_extent);
    // Tests against a segment, a sphere, a box and an oriented box
    virtual bool TestSegment(const Vector3* a_start, const Vector3* a_end, void* a_triangles);
    virtual bool TestSphere(float* a_point, void* a_triangles, float a_radius);
    virtual bool TestBox(const Vector3* a_center, const Vector3* a_extent,
                         void* a_triangles);
    virtual bool TestOrientedBox(const OrientedBox* a_box, void* a_triangles);
    // The same along a segment, a swept sphere and a swept box, filling in a_hit
    virtual bool CastSegment(const Vector3* a_start, const Vector3* a_end,
                             CollisionHit* a_hit);
    virtual bool CastSphere(const Vector3* a_start, const Vector3* a_end,
                            CollisionHit* a_hit, float a_radius);
    virtual bool CastBox(const Vector3* a_start, const Vector3* a_end,
                         const Vector3* a_extent, CollisionHit* a_hit);
    // Its a_index'th polygon (false if it has none)
    virtual bool GetPolygon(int a_index, CollisionPolygon* a_polygon) const;
    virtual void DebugDraw(void* a_color);
    // It was added to a world
    virtual void OnAdded();
    virtual void SetCenter(const Vector3* a_center);
    // Lets go of its triggers, its riders and its ground
    virtual void Detach();

    // What the object touched this frame
    CollisionContact* GetContacts();
    // Makes the object stand on a_ground (NULL for none), at its triangle a_triangle
    void SetGround(CollisionObject* a_ground, short a_triangle, const Vector3* a_normal);
    // Whether a_object stands on this one
    bool IsGroundOf(CollisionObject* a_object);
    // Starts (a_ignore true) or stops ignoring a_object
    bool Ignore(CollisionObject* a_object, bool a_ignore);
    // Stops ignoring every object
    void ClearIgnored();
    // Records that the object is in a_trigger, or has left it
    void AddTrigger(class CollisionTrigger* a_trigger);
    void RemoveTrigger(class CollisionTrigger* a_trigger);
    // Adds to what the object touched this frame
    void AddContact(CollisionContact* a_contact);

    const Vector3* GetCenter() const { return &m_center; }
    const Vector3* GetExtent() const { return &m_extent; }
    // Whether the object stops the ones in a group, and whether it's touched by them
    bool Blocks(CollisionObjectGroup a_group) const { return (m_blockMask & a_group) > 0; }
    bool IsTouchedBy(CollisionObjectGroup a_group) const { return (m_touchMask & a_group) > 0; }
    CollisionObjectGroup GetGroup() const { return (CollisionObjectGroup)m_group; }
    // Whether a_object is this one or one it ignores
    bool IsSelfOrIgnored(const CollisionObject* a_object) const {
        if (a_object == this) {
            return true;
        }
        if (m_ignored != 0) {
            for (int i = 0; i < MAX_IGNORED; i++) {
                if (m_ignored[i] == a_object) {
                    return true;
                }
            }
        }
        return false;
    }
    bool IsInTrigger(const class CollisionTrigger* a_trigger) const {
        for (int i = 0; i < m_triggerCount; i++) {
            if (a_trigger == m_triggers[i]) {
                return true;
            }
        }
        return false;
    }

    void LinkToGround(CollisionObject* a_ground) {
        if (m_ground != a_ground) {
            if (ListLink::m_next != 0) {
                ListLink::m_next->m_prev = ListLink::m_prev;
                ListLink::m_prev->m_next = ListLink::m_next;
                ListLink::m_prev = 0;
                ListLink::m_next = 0;
            }
            m_ground = a_ground;
            if (m_ground != 0) {
                ListLink* head = &m_ground->m_riders;
                ListLink::m_prev = head;
                ListLink::m_next = head->m_next;
                head->m_next->m_prev = this;
                head->m_next = this;
            }
        }
    }

    /* 0x0C */ class ICollide* m_collide;  // the object part it belongs to
    /* 0x10 */ int m_moveMode;             // a CollisionMoveMode
    // Called when the object touches another (a_touch 1) or is crushed by it (0, with no hit)
    /* 0x14 */ void (*m_onTouch)(CollisionObject* a_self, CollisionObject* a_other, int a_touch, CollisionHit* a_hit);
    /* 0x18 */ Vector3 m_movement;     // how the last move went, after collisions
    /* 0x24 */ Vector3 m_target;  // where it's moving to
    /* 0x30 */ Vector3 m_center;
    /* 0x3C */ Vector3 m_extent;
    /* 0x48 */ int m_kind;  // a CollisionObjectKind
    /* 0x4C */ CollisionWorld* m_world;
    /* 0x50 */ int m_movedStamp;  // the frame it was last put in the world's moved list
    /* 0x54 */ unsigned int m_queryStamp;  // the last query that saw it
    /* 0x58 */ int m_group;
    /* 0x5C */ int m_blockMask;  // the groups it stops
    /* 0x60 */ int m_touchMask;  // the groups it's touched by
    /* 0x64 */ class CollisionTrigger** m_triggers;
    /* 0x68 */ CollisionIndex* m_indexes[2];  // the indexes it's in (m_indexCount of them)
    /* 0x70 */ ListLink m_riders;             // the objects standing on it
    /* 0x78 */ CollisionObject* m_ground;        // the object it stands on
    /* 0x7C */ Vector3 m_groundNormal;                 // the normal of the ground there
    /* 0x88 */ CollisionObject** m_ignored;
    /* 0x8C */ short m_triggerCount;
    /* 0x8E */ short m_triggerCapacity;
    /* 0x90 */ short m_indexCount;
    /* 0x92 */ short m_groundTriangle;  // the ground's triangle
    /* 0x94 */ CollisionContact* m_contacts;
    /* 0x98 */ unsigned int m_contactFrame;
    /* 0x9C */ int m_moveFlags;  // COLLISION_ flags
};

#endif
