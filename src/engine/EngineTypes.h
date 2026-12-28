#ifndef ENGINE_ENGINETYPES_H
#define ENGINE_ENGINETYPES_H

// The file name is made up (the original's isn't known).
// Engine types used by many files: vectors and their maths, list links and an oriented box.
// RwV3d and RwSphere are RenderWare's own names; the other names are made up, and unknown things
// keep their address names.

#include <math.h>
#include <cstdlib>
#include <cstring>
#include <new>
#include "engine/util/Array.h"

// RenderWare's vector
struct RwV3d {
    /* 0x00 */ float x;
    /* 0x04 */ float y;
    /* 0x08 */ float z;
};

// RenderWare's bounding sphere
struct RwSphere {
    /* 0x00 */ RwV3d center;
    /* 0x0C */ float radius;
};

// A second 3D vector (only inline code is known)
struct Vector3Inline {
    Vector3Inline() {}
    Vector3Inline(float a_x, float a_y, float a_z) : x(a_x), y(a_y), z(a_z) {}
    Vector3Inline operator+(const Vector3Inline& a_other) const {
        return Vector3Inline(x + a_other.x, y + a_other.y, z + a_other.z);
    }
    Vector3Inline operator-(const Vector3Inline& a_other) const {
        return Vector3Inline(x - a_other.x, y - a_other.y, z - a_other.z);
    }
    Vector3Inline operator-() const { return Vector3Inline(-x, -y, -z); }
    Vector3Inline operator*(float a_scale) const {
        return Vector3Inline(x * a_scale, y * a_scale, z * a_scale);
    }
    Vector3Inline& operator-=(const Vector3Inline& a_other) {
        x -= a_other.x;
        y -= a_other.y;
        z -= a_other.z;
        return *this;
    }
    float LengthSquared() const { return x * x + y * y + z * z; }
#if AVOID_UB
    // x, y and z aren't an array, so they can't be indexed through &x
    float& operator[](int a_axis) { return a_axis == 0 ? x : (a_axis == 1 ? y : z); }
    const float& operator[](int a_axis) const { return a_axis == 0 ? x : (a_axis == 1 ? y : z); }
#else
    float& operator[](int a_axis) { return (&x)[a_axis]; }
    const float& operator[](int a_axis) const { return (&x)[a_axis]; }
#endif
    /* 0x00 */ float x, y, z;
};

// A 3D vector. The default constructor is defined after the class, so a file that uses it before
// seeing the definition calls the out-of-line copy (0x80007C74).
struct Vector3 {
    Vector3();
    Vector3(float a_x, float a_y, float a_z) : x(a_x), y(a_y), z(a_z) {}
    // 0x80009D5C
    Vector3(const Vector3& a_other) : x(a_other.x), y(a_other.y), z(a_other.z) {}
    Vector3(const RwV3d& a_other) : x(a_other.x), y(a_other.y), z(a_other.z) {}
    // 0x80009CCC
    Vector3& operator=(const Vector3& a_other) {
        x = a_other.x;
        y = a_other.y;
        z = a_other.z;
        return *this;
    }
    Vector3& operator=(const RwV3d& a_other) {
        x = a_other.x;
        y = a_other.y;
        z = a_other.z;
        return *this;
    }
    // Usable as RenderWare's vector
    operator const RwV3d&() const { return *reinterpret_cast<const RwV3d*>(this); }
#if AVOID_UB
    float& operator[](int a_axis) { return a_axis == 0 ? x : (a_axis == 1 ? y : z); }
    const float& operator[](int a_axis) const { return a_axis == 0 ? x : (a_axis == 1 ? y : z); }
#else
    // 0x80009CF4
    float& operator[](int a_axis) { return (&x)[a_axis]; }
    // 0x80009CE8
    const float& operator[](int a_axis) const { return (&x)[a_axis]; }
#endif
    // 0x80009D78
    Vector3 operator-(const Vector3& a_other) const {
        return Vector3(x - a_other.x, y - a_other.y, z - a_other.z);
    }
    Vector3 operator-() const {
        return Vector3(-x, -y, -z);
    }
    Vector3 operator+(const Vector3& a_other) const {
        return Vector3(x + a_other.x, y + a_other.y, z + a_other.z);
    }
    Vector3 operator*(float a_scale) const {
        return Vector3(x * a_scale, y * a_scale, z * a_scale);
    }
    Vector3& operator+=(const Vector3& a_other) {
        x += a_other.x;
        y += a_other.y;
        z += a_other.z;
        return *this;
    }
    Vector3& operator-=(const Vector3& a_other) {
        x -= a_other.x;
        y -= a_other.y;
        z -= a_other.z;
        return *this;
    }
    Vector3& operator*=(float a_scale) {
        x *= a_scale;
        y *= a_scale;
        z *= a_scale;
        return *this;
    }
    float LengthSquared() const { return x * x + y * y + z * z; }
    // Not Length: a second function of that name beside String::Length made the compiler's output
    // for IThink_FS_Player.cpp differ from run to run.
    float Magnitude() const;
    float DistanceTo(const Vector3& a_point) const { return (*this - a_point).Magnitude(); }
    // 0x80009D00
    // The axis (0-2) with the largest magnitude
    int DominantAxis() const {
        float absX = fabsf(x);
        float absY = fabsf(y);
        float absZ = fabsf(z);
        if (absX > absY) {
            return absX > absZ ? 0 : 2;
        }
        return absY > absZ ? 1 : 2;
    }
    /* 0x00 */ float x, y, z;
};

// A RenderWare vector as a Vector3
inline const Vector3& AsVector3(const RwV3d& a_vector) {
    return reinterpret_cast<const Vector3&>(a_vector);
}

inline float Dot(const Vector3Inline& a_left, const Vector3Inline& a_right) {
    return a_left.x * a_right.x + a_left.y * a_right.y + a_left.z * a_right.z;
}
inline float Dot(const Vector3& a_left, const Vector3& a_right) {
    return a_left.x * a_right.x + a_left.y * a_right.y + a_left.z * a_right.z;
}
inline float Dot(const Vector3& a_left, const Vector3Inline& a_right) {
    return a_left.x * a_right.x + a_left.y * a_right.y + a_left.z * a_right.z;
}
inline float Dot(const Vector3Inline& a_left, const Vector3& a_right) {
    return a_left.x * a_right.x + a_left.y * a_right.y + a_left.z * a_right.z;
}
inline Vector3 Cross(const Vector3& a_left, const Vector3& a_right) {
    return Vector3(a_left.y * a_right.z - a_left.z * a_right.y,
                   a_left.z * a_right.x - a_left.x * a_right.z,
                   a_left.x * a_right.y - a_left.y * a_right.x);
}

inline float Length(const Vector3& a_vector) {
    return sqrtf(a_vector.LengthSquared());
}
inline float Vector3::Magnitude() const {
    return ::Length(*this);
}
inline bool IsZero(const Vector3& a_vector) {
    return a_vector.x == 0.0f && a_vector.y == 0.0f && 0.0f == a_vector.z;
}
// Whether each component is within a_epsilon of the other's
inline bool IsNear(const Vector3& a_first, const Vector3& a_second, float a_epsilon) {
    if (fabsf(a_first.x - a_second.x) > a_epsilon) {
        return false;
    }
    if (fabsf(a_first.y - a_second.y) > a_epsilon) {
        return false;
    }
    if (fabsf(a_first.z - a_second.z) > a_epsilon) {
        return false;
    }
    return true;
}
inline float DistanceSquared(const Vector3& a_from, const Vector3& a_to) {
    return (a_from - a_to).LengthSquared();
}
inline float Distance(const Vector3& a_from, const Vector3& a_to) {
    return sqrtf(DistanceSquared(a_from, a_to));
}

inline float Clamp(const float& a_value, const float& a_min, const float& a_max) {
    return a_value < a_min ? a_min : (a_value > a_max ? a_max : a_value);
}
inline int Clamp(const int& a_value, const int& a_min, const int& a_max) {
    if (a_value < a_min) {
        return a_min;
    }
    if (a_value > a_max) {
        return a_max;
    }
    return a_value;
}

// Clamp written with ifs, which some files need to match
inline float ClampToRange(const float& a_value, const float& a_min, const float& a_max) {
    if (a_value < a_min) {
        return a_min;
    }
    if (a_value > a_max) {
        return a_max;
    }
    return a_value;
}

// The smaller and the larger of two numbers
inline float Lesser(const float& a_first, const float& a_second) {
    return a_first < a_second ? a_first : a_second;
}
inline float Greater(const float& a_first, const float& a_second) {
    return a_first > a_second ? a_first : a_second;
}

// a_fraction of the way from a_from to a_to
inline float Lerp(float a_from, float a_to, float a_fraction) {
    return a_fraction * (a_to - a_from) + a_from;
}

// A random number from a_min to a_max
inline float RandRange(float a_min, float a_max) {
    float fraction = rand() / 32767.0f;
    return fraction * (a_max - a_min) + a_min;
}


// An oriented box: its axes, half extents along them and center (no code of its own is known)
struct OrientedBox {
    /* 0x00 */ Vector3 m_axes[3];
    /* 0x24 */ Vector3Inline m_halfExtents;
    /* 0x30 */ Vector3Inline m_center;
};

// A link in a doubly linked list: next, then previous. A list's head is a link too, pointing at
// itself when the list is empty.
struct ListLink {
    /* 0x00 */ ListLink* m_next;
    /* 0x04 */ ListLink* m_prev;
};

// An iterator over a list of T: T derives from ListLink, the head is a bare link. Files start one
// with the constructor or with Begin; the choice changes their code.
// (The k-d tree's iterator, EntryIterator, may be the same template.)
template <class T>
struct ListIterator {
    ListIterator() {
        m_node = 0;
        m_head = 0;
    }
    ListIterator(ListLink* a_head) {
        ListIterator* self = this;
        self->m_node = static_cast<T*>(a_head->m_next);
        self->m_head = a_head;
    }
    // Starts at the front
    void Begin(ListLink* a_head) {
        ListIterator* self = this;
        self->m_node = static_cast<T*>(a_head->m_next);
        self->m_head = a_head;
    }
    // Starts at the back
    void BeginBack(ListLink* a_head) {
        ListIterator* self = this;
        self->m_node = static_cast<T*>(a_head->m_prev);
        self->m_head = a_head;
    }
    // Not at the end yet
    bool IsValid() { return m_head != 0 && static_cast<ListLink*>(m_node) != m_head; }
    void operator++() { m_node = static_cast<T*>(m_node->ListLink::m_next); }
    void operator--() { m_node = static_cast<T*>(m_node->ListLink::m_prev); }
    // Reads the link as const: a loop that unlinks the current entry needs that to match
    void operator++(int) {
        const ListLink* link = m_node;
        m_node = static_cast<T*>(link->m_next);
    }
    T* operator*() { return m_node; }

    /* 0x00 */ T* m_node;          // the current entry
    /* 0x04 */ ListLink* m_head;
};

// A random number from 0 to a_count - 1
inline unsigned int RandomBelow(unsigned int a_count) {
    return (unsigned int)rand() % a_count;
}

// Lesser and Greater written with an if, which some files need to match
inline float MinFloat(const float& a_first, const float& a_second) {
    if (a_first < a_second) {
        return a_first;
    }
    return a_second;
}

inline float MaxFloat(const float& a_first, const float& a_second) {
    if (a_first > a_second) {
        return a_first;
    }
    return a_second;
}

#endif
