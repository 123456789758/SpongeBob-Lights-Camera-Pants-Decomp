#ifndef GAME_BO_WATCHLIGHTWALL_H
#define GAME_BO_WATCHLIGHTWALL_H

#include "engine/physics/Plane.h"
#include "engine/math/Vector3Normalize.h"

// Breakin' Out: one side of the area the watch lights keep to, where their wall spots are drawn.
// The file name is made up (the original's isn't known). The names are made up.

struct BO_WatchlightWall {
    // 0x80234EAC
    BO_WatchlightWall(Vector3 a_start, Vector3 a_end) {
        m_start.x = a_start.x;
        m_start.y = a_start.y;
        m_start.z = a_start.z;
        m_end.x = a_end.x;
        m_end.y = a_end.y;
        m_end.z = a_end.z;
        Vector3 top = a_start + Vector3(0.0f, 1.0f, 0.0f);
        Vector3 up = top - a_start;
        Vector3 edge = a_end - a_start;
        m_plane.m_normal = Cross(edge, up);
        SetUnitLength(m_plane.m_normal);
        m_plane.m_distance = Dot(m_plane.m_normal, a_start);
    }

    /* 0x00 */ Vector3 m_start;
    /* 0x0C */ Vector3 m_end;
    /* 0x18 */ Plane m_plane;
    /* 0x28 */ float m_lightDistanceSq;  // how far the light is, worked out each frame
};

#endif
