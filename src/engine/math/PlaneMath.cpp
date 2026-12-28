// The file name is made up (the original's isn't known).
// Plane maths: moving a plane by a matrix, which side of a plane points are, clipping a polygon by
// a plane, and where two planes meet. The names are made up; unknown things keep their address
// names.
#include "engine/physics/CollisionMeshData.h"
#include "engine/camera/Camera.h"
#include <math.h>

// 0x8009674C
// Moves the plane by the matrix
void TransformPlane(ViewPlane* a_plane, const RwMatrixTag* a_matrix) {
    Vector3 pos(a_matrix->pos);
    float normalX = a_plane->m_normal.x;
    float normalY = a_plane->m_normal.y;
    float normalZ = a_plane->m_normal.z;
    float movedX =
        normalX * a_matrix->right.x + normalY * a_matrix->up.x + normalZ * a_matrix->at.x;
    float movedY =
        normalX * a_matrix->right.y + normalY * a_matrix->up.y + normalZ * a_matrix->at.y;
    float movedZ =
        normalX * a_matrix->right.z + normalY * a_matrix->up.z + normalZ * a_matrix->at.z;
    a_plane->m_normal.x = movedX;
    a_plane->m_normal.y = movedY;
    a_plane->m_normal.z = movedZ;
    a_plane->m_distance += Dot(pos, a_plane->m_normal);
}

// 0x800967E0
// Which side of the plane the points are on: 0 on it, 1 in front, 2 behind, 3 both
int Plane::ClassifyPoints(const Vector3* a_points, int a_count, float a_epsilon) const {
    int sides = 0;
    for (int i = 0; i < a_count; i++) {
        float distance = DistanceTo(a_points[i]);
        if (distance > a_epsilon) {
            sides |= SIDE_FRONT;
        } else if (distance < -a_epsilon) {
            sides |= SIDE_BEHIND;
        }
    }
    if (sides == 0) {
        return 0;
    }
    if (sides == 1) {
        return 1;
    }
    return sides == 2 ? 2 : 3;
}

// 0x8009687C
// Keeps the part of the polygon in front of the plane; returns its vertex count
int Plane::ClipPolygon(const Vector3* a_vertices, int a_count, Vector3* a_out) const {
    bool prevIn;
    const Vector3* prev = a_vertices + a_count - 1;
    Vector3* output = a_out;
    float prevDistance = DistanceTo(*prev);
    prevIn = prevDistance > 0.0f;
    for (int i = 0; i < a_count; i++) {
        const Vector3* current = a_vertices;
        if (prevIn) {
            *output++ = *prev;
        }
        float distance = DistanceTo(*current);
        bool currentIn = distance > 0.0f;
        if (prevIn != currentIn) {
            float fraction = -prevDistance / (distance - prevDistance);
            *output++ = *prev + (*current - *prev) * fraction;
        }
        a_vertices++;
        prev = current;
        prevDistance = distance;
        prevIn = currentIn;
    }
    return output - a_out;
}

// 0x800969D4
// Where two planes meet: a point on the line and its direction; false if they're nearer parallel
// than a_epsilon
bool IntersectPlanes(const Plane* a_first, const Plane* a_second, Vector3* a_point,
                     Vector3* a_direction, float a_epsilon) {
    float cosine = Dot(a_first->m_normal, a_second->m_normal);
    float det = 1.0f - cosine * cosine;
    if (fabsf(det) < a_epsilon) {
        return false;
    }
    float invDet = 1.0f / det;
    float firstScale = invDet * (a_first->m_distance - cosine * a_second->m_distance);
    float secondScale = invDet * (a_second->m_distance - cosine * a_first->m_distance);
    a_direction->x = a_first->m_normal.y * a_second->m_normal.z - a_first->m_normal.z * a_second->m_normal.y;
    a_direction->y = a_first->m_normal.z * a_second->m_normal.x - a_first->m_normal.x * a_second->m_normal.z;
    a_direction->z = a_first->m_normal.x * a_second->m_normal.y - a_first->m_normal.y * a_second->m_normal.x;
    *a_point = a_first->m_normal * firstScale + a_second->m_normal * secondScale;
    return true;
}
