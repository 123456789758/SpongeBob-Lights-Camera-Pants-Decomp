// The file name is made up (the original's isn't known).
// Spline, an object of type 6: a path through points, each with a tangent, an angle and the angle's
// tangent. A place on it is a point's index plus how far it is along to the next. The names are
// made up; unknown things keep their address names.
#include "engine/objects/GameObject.h"
#include "engine/world/World.h"
#include "engine/objects/Spline.h"
#include "engine/math/VectorSet.h"

inline Vector3::Vector3() {}

// 0x80027BDC
Spline::Spline(const GameObjectHandle& a_handle, int a_typeFlags)
    : GameObject(a_handle, a_typeFlags | TYPE_FLAG_SPLINE) {
    m_closed = false;
    m_points = 0;
    m_pointCount = 0;
    m_length = 0.0f;
}

// 0x80027C3C
Spline::~Spline() {}

// 0x80027CA4
bool Spline::Init(World* a_world, ObjectData* a_data) {
    SplineData* data = static_cast<SplineData*>(a_data);
    GameObject::Init(a_world, a_data);
    m_closed = data->m_closed != 0;
    SplinePointsChunk* chunk = static_cast<SplinePointsChunk*>(data->FindChunk(0xA0007));
    if (chunk != 0 && chunk->m_pointCount > 0) {
        m_pointCount = chunk->m_pointCount;
        m_points = chunk->m_points;
        m_length = 0.0f;
        int segments = m_closed ? m_pointCount : m_pointCount - 1;
        for (int i = 0; i < segments; i++) {
            m_length += m_points[i].m_length;
        }
    }
    return true;
}

inline unsigned int Spline::FindNearestPoint(const Vector3* a_position) const {
    if (m_pointCount == 0) {
        return 0;
    }
    unsigned int nearest = 0;
    float best = DistanceSquared(*a_position, m_points[0].m_position);
    for (int i = 1; i < m_pointCount; i++) {
        float dist = DistanceSquared(*a_position, m_points[i].m_position);
        if (dist < best) {
            best = dist;
            nearest = i;
        }
    }
    return nearest;
}

// 0x80027E94
float Spline::FindNearestPlace(float a_place, const Vector3* a_position) {
    if (m_pointCount == 0) {
        return 0.0f;
    }
    float start;
    float dist;
    float step;
    float best;
    float next;
    Vector3 position;
    // Steps forwards from start, 1/12 of a unit at a time, while that gets nearer
    start = a_place < 0.0f ? FindNearestPoint(a_position) : a_place;
    best = start;
    GetPosition(start, &position);
    dist = (position - *a_position).LengthSquared();
    step = 1.0f / 12.0f;
    next = start;
    bool more = Advance(step, &next);
    GetPosition(next, &position);
    float nextDist = (position - *a_position).LengthSquared();
    if (nextDist < dist) {
        dist = nextDist;
        best = next;
        while (more) {
            more = Advance(step, &next);
            GetPosition(next, &position);
            nextDist = (position - *a_position).LengthSquared();
            if (nextDist > dist) {
                break;
            }
            dist = nextDist;
            best = next;
        }
    } else {
        // Backwards instead
        next = start;
        more = Advance(-step, &next);
        GetPosition(next, &position);
        nextDist = (position - *a_position).LengthSquared();
        if (nextDist < dist) {
            dist = nextDist;
            best = next;
            while (more) {
                more = Advance(-step, &next);
                GetPosition(next, &position);
                nextDist = (position - *a_position).LengthSquared();
                if (nextDist > dist) {
                    break;
                }
                dist = nextDist;
                best = next;
            }
        }
    }
    return best;
}

// The point a fraction of the way along the Hermite curve from a_from to a_to
static inline void Hermite(Vector3* a_out, const Vector3& a_from, const Vector3& a_fromTangent,
                           const Vector3& a_to, const Vector3& a_toTangent, float a_fraction) {
    float squared = a_fraction * a_fraction;
    float cubed = squared * a_fraction;
    float blend = -2.0f * cubed + 3.0f * squared;
    a_out->x = blend * (a_to.x - a_from.x) + a_from.x;
    a_out->y = blend * (a_to.y - a_from.y) + a_from.y;
    a_out->z = blend * (a_to.z - a_from.z) + a_from.z;
    AddScaled(*a_out, a_fromTangent, 3.0f * (a_fraction + (cubed - 2.0f * squared)));
    AddScaled(*a_out, a_toTangent, 3.0f * (cubed - squared));
}

// 0x80028298
void Spline::GetPosition(float a_place, Vector3* a_out) {
    int index = (int)a_place;
    SplinePoint* from = &m_points[index];
    SplinePoint* to = &m_points[(index + 1) % m_pointCount];
    Hermite(a_out, from->m_position, from->m_tangent, to->m_position, to->m_tangent, a_place - index);
}

// The direction of the Hermite curve there (not normalised)
static inline void HermiteDirection(Vector3* a_out, const Vector3& a_from,
                                    const Vector3& a_fromTangent, const Vector3& a_to,
                                    const Vector3& a_toTangent, float a_fraction) {
    float squared = a_fraction * a_fraction;
    float weight = 6.0f * (squared - a_fraction);
    float tangentScale = 1.0f;
    a_out->x = a_from.x * weight;
    a_out->y = a_from.y * weight;
    a_out->z = a_from.z * weight;
    AddScaled(*a_out, a_fromTangent, tangentScale * (3.0f + (9.0f * squared - 12.0f * a_fraction)));
    AddScaled(*a_out, a_toTangent, tangentScale * (9.0f * squared - 6.0f * a_fraction));
    AddScaled(*a_out, a_to, 6.0f * (a_fraction - squared));
}

// 0x800283C4
void Spline::GetDirection(float a_place, Vector3* a_out) {
    int index = (int)a_place;
    SplinePoint* from = &m_points[index];
    SplinePoint* to = &m_points[(index + 1) % m_pointCount];
    HermiteDirection(a_out, from->m_position, from->m_tangent, to->m_position, to->m_tangent,
                     a_place - index);
    float length = sqrtf(a_out->LengthSquared());
    if (length == 0.0f) {
        a_out->x = a_out->y = a_out->z = 0.0f;
    } else {
        float inv = 1.0f / length;
        a_out->x *= inv;
        a_out->y *= inv;
        a_out->z *= inv;
    }
}

// 0x80028658
float Spline::GetAngle(float a_place) {
    int index = (int)a_place;
    SplinePoint* from = &m_points[index];
    float fromAngle = from->m_angle;
    SplinePoint* to = &m_points[(index + 1) % m_pointCount];
    float toAngle = to->m_angle;
    // The shorter way round
    if (fabsf(toAngle - fromAngle) > 3.1415927f) {
        if (toAngle > fromAngle) {
            toAngle -= 6.2831855f;
        } else {
            toAngle += 6.2831855f;
        }
    }
    float fraction = a_place - index;
    float squared = fraction * fraction;
    float cubed = squared * fraction;
    return fromAngle * (1.0f + (2.0f * cubed - 3.0f * squared)) +
           from->m_angleTangent * (3.0f * (fraction + (cubed - 2.0f * squared))) +
           to->m_angleTangent * (3.0f * (cubed - squared)) +
           toAngle * (-2.0f * cubed + 3.0f * squared);
}

// 0x80028748
bool Spline::Advance(float a_distance, float* a_place) {
    int index = (int)*a_place;
    *a_place -= index;
    if (a_distance >= 0.0f) {
        if (!m_closed && index == m_pointCount - 1) {
            *a_place = m_pointCount - 1;
            return false;
        }
        for (;;) {
            float fraction = *a_place;
            float length = m_points[index].m_length;
            float step = a_distance / length;
            if (fraction + step < 1.0f) {
                *a_place = fraction + (index + step);
                return true;
            }
            index++;
            if (m_closed && index == m_pointCount) {
                index = 0;
            } else if (!m_closed && index == m_pointCount - 1) {
                *a_place = m_pointCount - 1;
                return false;
            }
            a_distance -= (1.0f - fraction) * length;
            *a_place = 0.0f;
        }
    } else {
        for (;;) {
            float fraction = *a_place;
            float length = m_points[index].m_length;
            float step = a_distance / length;
            if (fraction + step >= 0.0f) {
                *a_place = fraction + (index + step);
                return true;
            }
            if (--index < 0) {
                if (m_closed) {
                    index = m_pointCount - 1;
                } else {
                    *a_place = 0.0f;
                    return false;
                }
            }
            a_distance += fraction * length;
            *a_place = 1.0f;
        }
    }
}

// 0x80028938
float Spline::GetDistanceBetween(float a_from, float a_to) {
    int fromIndex = (int)a_from;
    float fromFraction = a_from - fromIndex;
    int toIndex = (int)a_to;
    float toFraction = a_to - toIndex;
    float distance = 0.0f;
    if (fromIndex < toIndex) {
        distance += (1.0f - fromFraction) * m_points[fromIndex].m_length;
        fromFraction = 0.0f;
        while (++fromIndex < toIndex) {
            distance += m_points[fromIndex].m_length;
        }
    } else if (fromIndex > toIndex) {
        distance -= fromFraction * m_points[fromIndex].m_length;
        fromFraction = 1.0f;
        while (--fromIndex > toIndex) {
            distance -= m_points[fromIndex].m_length;
        }
    }
    distance += m_points[fromIndex].m_length * (toFraction - fromFraction);
    // On a closed path, the shorter way round
    if (m_closed && m_length < 2.0f * fabsf(distance)) {
        if (distance < 0.0f) {
            distance += m_length;
        } else {
            distance -= m_length;
        }
    }
    return distance;
}

// 0x80028A7C
float Spline::GetDistanceTo(float a_place) {
    int index = (int)a_place;
    float distance = m_points[index].m_length * (a_place - index);
    for (int i = 0; i < index; i++) {
        distance += m_points[i].m_length;
    }
    return distance;
}

// 0x80028B70
float Spline::GetPlaceAt(float a_distance) {
    for (int i = 0; i < m_pointCount; i++) {
        if (a_distance < m_points[i].m_length) {
            return i + a_distance / m_points[i].m_length;
        }
        a_distance -= m_points[i].m_length;
    }
    // Past the end
    return -1.0f;
}
