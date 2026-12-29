// The file name is made up (the original's isn't known).
// A rope (Rope.h): points joined by links of a set length, stepped by Verlet integration and pulled
// back to length a few times a step. The names are made up; unknown things keep their address names.

#include "engine/physics/Rope.h"

inline Vector3::Vector3() {}

static inline void SetZero(Vector3* a_vector) {
    a_vector->x = a_vector->y = a_vector->z = 0.0f;
}

// 0x80011A9C
Rope::Rope(unsigned int a_linkCount, const Vector3* a_force, float a_length,
           int a_iterations) {
    unsigned int pointCount = a_linkCount + 1;
    m_points.Resize(pointCount);
    m_oldPoints.Resize(pointCount);
    m_forces.Resize(pointCount);
    m_links.Resize(a_linkCount);
    m_force = *a_force;
    SetZero(&m_start);
    SetZero(&m_end);
    m_iterations = a_iterations;
    m_holdEnd = true;
    unsigned int i;
    for (i = 0; i < m_points.m_size; i++) {
        SetZero(&m_points.m_data[i]);
        SetZero(&m_oldPoints.m_data[i]);
        SetZero(&m_forces.m_data[i]);
    }
    for (i = 0; i < m_links.m_size; i++) {
        m_links.m_data[i].m_first = i;
        m_links.m_data[i].m_second = i + 1;
        m_links.m_data[i].m_length = a_length;
    }
}

// 0x80011C8C
Rope::~Rope() {}

// 0x80011D38
void Rope::Reset(Vector3* a_start, Vector3* a_end) {
    m_start = *a_start;
    m_end = *a_end;
    unsigned int count = m_points.Size();
    for (unsigned int i = 0; i < count; i++) {
        //! @bug: divides by the number of points, not one less, so the last point falls short of a_end.
        //! Nothing uses this: its one caller is the hanging rope, which no level places
#if FIX_BUGS
        float fraction = count > 1 ? (float)i / (float)(count - 1) : 0.0f;
#else
        float fraction = (float)i / (float)count;
#endif
        m_points[i] = *a_start * (1.0f - fraction) + *a_end * fraction;
        m_oldPoints[i] = m_points[i];
    }
}

// 0x80011E50
void Rope::Step(float a_deltaTime) {
    ApplyForce();
    Integrate(a_deltaTime);
    SatisfyLinks();
}

// 0x80011E9C
void Rope::Integrate(float a_deltaTime) {
    float deltaTimeSq = a_deltaTime * a_deltaTime;
    for (unsigned int i = 0; i < m_points.m_size; i++) {
        Vector3* point = &m_points[i];
        Vector3* oldPoint = &m_oldPoints[i];
        Vector3* force = &m_forces[i];
        float pointZ = point->z, pointY = point->y, pointX = point->x;
        Vector3 current(pointX, pointY, pointZ);
        *point += (current - *oldPoint) + *force * deltaTimeSq;
        *oldPoint = current;
    }
}

// 0x80011F64
void Rope::SatisfyLinks() {
    for (int i = 0; i < m_iterations; i++) {
        for (unsigned int j = 0; j < m_links.m_size; j++) {
            RopeLink* link = &m_links[j];
            Vector3* first = &m_points[link->m_first];
            Vector3* second = &m_points[link->m_second];
            float deltaX, deltaY, deltaZ;
            deltaZ = second->z - first->z;
            deltaY = second->y - first->y;
            deltaX = second->x - first->x;
            Vector3 delta(deltaX, deltaY, deltaZ);
            float length = sqrtf(Dot(delta, delta));
            if (length) {
                float stretch = (length - link->m_length) / length;
                *first += delta * 0.5f * stretch;
                *second -= delta * 0.5f * stretch;
            }
        }
        m_points.m_data[0] = m_start;
        if (m_holdEnd) {
            m_points.m_data[m_points.m_size - 1] = m_end;
        }
    }
}

// 0x800121B8
void Rope::ApplyForce() {
    for (unsigned int i = 0; i < m_forces.m_size; i++) {
        m_forces.m_data[i] = m_force;
    }
}
