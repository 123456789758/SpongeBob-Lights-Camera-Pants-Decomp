#ifndef ENGINE_SPLINE_H
#define ENGINE_SPLINE_H

// The file name is made up (the original's isn't known).
// Spline, an object of type 6: a path. The names are made up; unknown things keep their address
// names.

#include "engine/objects/GameObject.h"
#include "game/system/GameObjectType.h"

// What a path is made from
struct SplineData : public ObjectData {
    /* 0x60 */ bool m_closed;  // the last point joins the first
};

struct SplinePoint {
    /* 0x00 */ Vector3 m_position;
    /* 0x0C */ Vector3 m_tangent;
    /* 0x18 */ float m_angle;  // in radians
    /* 0x1C */ float m_angleTangent;
    /* 0x20 */ float m_length;  // to the next point
};

// A path's points (chunk 0xA0007 of its data)
struct SplinePointsChunk : public ObjectDataChunk {
    /* 0x08 */ int m_pointCount;
    /* 0x0C */ SplinePoint* m_points;
};

// A spline through points. A place on it is a point's index plus how far it is along to the next
// point (0 to 1).
class Spline : public GameObject {
public:
    Spline(const GameObjectHandle& a_handle, int a_typeFlags);
    virtual ~Spline();
    virtual bool Init(World* a_world, ObjectData* a_data);
    // 0x80028BF0
    virtual unsigned int GetType() { return GOT_SPLINE; }
    // The index of the point nearest the position
    unsigned int FindNearestPoint(const Vector3* a_position) const;
    // The place nearest the position, searching from a_place (from the nearest point if negative)
    float FindNearestPlace(float a_place, const Vector3* a_position);
    // The position, the direction and the angle at a place
    void GetPosition(float a_place, Vector3* a_out);
    void GetDirection(float a_place, Vector3* a_out);
    float GetAngle(float a_place);
    // Moves a place along by a distance (false if it ran off an end of an open path)
    bool Advance(float a_distance, float* a_place);
    // The distance from one place to another (the shorter way round a closed path)
    float GetDistanceBetween(float a_from, float a_to);
    // The distance from the start to a place
    float GetDistanceTo(float a_place);
    // The place a distance from the start (-1 if past the end)
    float GetPlaceAt(float a_distance);

    /* 0x70 */ bool m_closed;  // closed
    /* 0x74 */ int m_pointCount;   // how many points
    /* 0x78 */ SplinePoint* m_points;
    /* 0x7C */ float m_length;  // really its length
};

#endif
