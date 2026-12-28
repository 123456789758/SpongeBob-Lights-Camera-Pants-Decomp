#ifndef ENGINE_ZONECOLLISIONWORLD_H
#define ENGINE_ZONECOLLISIONWORLD_H

// The file name is made up (the original's isn't known).
// The game's collision world (ZoneCollisionWorld.cpp): zones joined by portals, and the collision
// materials. The names are made up; unknown things keep their address names.

#include "engine/physics/CollisionWorld.h"
#include "engine/util/SharedString.h"
#include "engine/util/ValueArray.h"

// A collision material: its name (and the name's hash, which the materials are sorted by), whether
// it can be climbed and hung from, its friction (m_friction) and whether things bounce off it. Named after
// the XML's "Name", "Climb", "Hang", "Friction" and "Reflect"
struct CollisionMaterial {
    /* 0x00 */ unsigned int m_nameHash;
    /* 0x04 */ String m_name;
    /* 0x08:0 */ unsigned int m_hang : 1;
    /* 0x08:1 */ unsigned int m_climb : 1;
    /* 0x0C */ float m_friction;
    /* 0x10 */ float unk10;  // set to 1, never read
    /* 0x14 */ bool m_reflect;
    /* 0x18 */ String unk18;  // never set or read
    /* 0x1C */ int unk1C;     // never read (only AVOID_UB builds set it)
};

// A portal's plane: its normal, and how far along it the plane is from the origin
struct PortalPlane {
    // How far a_point is in front of the plane
    float DistanceTo(const Vector3& a_point) const { return Dot(m_normal, a_point) - m_distance; }

    /* 0x00 */ Vector3Inline m_normal;
    /* 0x0C */ float m_distance;
};

// Portal::m_flags
enum {
    PORTAL_CLOSED = 1  // not looked through (the scripts' PortalEnable)
};

// A portal out of a zone: a polygon in a plane, the zone on the other side (its index, -1 for none),
// its name and its flags
struct Portal {
    /* 0x00 */ int m_type;
    /* 0x04 */ int unk4;  // never read, 0 in all the game's levels
    /* 0x08 */ int m_vertexCount;
    /* 0x0C */ Vector3Inline* m_vertices;
    /* 0x10 */ PortalPlane m_plane;
    /* 0x20 */ int m_zone;
    /* 0x24 */ const char* m_name;
    /* 0x28 */ unsigned int m_flags;  // PORTAL_ flags
};

class GameObject;
// A zone (Zone.h): the collision world's indexes are keyed by them
class Zone;

// The zones
struct WorldZones {
    /* 0x00 */ int unk0[8];  // not used through this view
    /* 0x20 */ Zone** m_zones;
};

// Searches the zone a query is in and the one through a portal it reaches
class ZoneCollisionWorld : public CollisionWorld {
public:
    ZoneCollisionWorld(WorldZones* a_world);

    virtual bool GatherSegmentIndexes(CollisionKey a_key, const Vector3* a_start, const Vector3* a_end);
    virtual bool GatherBoxIndexes(CollisionKey a_key, const Vector3* a_center, const Vector3* a_extent);
    virtual bool GetNewKeys(CollisionKey a_key, const Vector3* a_oldCenter, const Vector3* a_center,
                            const Vector3* a_extent, CollisionKey* a_keys, int* a_count);
    virtual bool OnObjectPlaced(CollisionObject* a_object, bool a_added);
    virtual ~ZoneCollisionWorld();

    // The zone a move from a_from to a_to in a_zone ends up in
    Zone* FindZoneAfterMove(Zone* a_zone, const Vector3& a_from, const Vector3& a_to);
    // The material with the given name's hash (NULL if none)
    CollisionMaterial* FindMaterial(unsigned int a_nameHash) const;
    // Adds a material (false if there's one with its name already)
    bool AddMaterial(CollisionMaterial* a_material);
    // Loads the materials
    void LoadMaterials();
    int GetSegmentZones(CollisionKey a_zone, const Vector3* a_start, const Vector3* a_end, CollisionKey* a_zones);
    int GetBoxZones(CollisionKey a_zone, const Vector3* a_center, const Vector3* a_extent, CollisionKey* a_zones);

    /* 0x140 */ ValueArray<CollisionMaterial> m_materials;
    /* 0x150 */ WorldZones* m_world;
};

#endif
