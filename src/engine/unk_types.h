#ifndef ENGINE_UNK_TYPES_H
#define ENGINE_UNK_TYPES_H

#include <math.h>
#include <cstdlib>
#include <cstring>
#include <new>
#include "engine/util/unk_80009A94.h"

// Engine types used by more than one file, under placeholder names until their real ones turn up.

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

// A 3D vector (only inline code is known; named after the first function using it)
struct Struct_800059D4 {
    Struct_800059D4() {}
    Struct_800059D4(float x, float y, float z) : x(x), y(y), z(z) {}
    Struct_800059D4 operator+(const Struct_800059D4& v) const { return Struct_800059D4(x + v.x, y + v.y, z + v.z); }
    Struct_800059D4 operator-(const Struct_800059D4& v) const { return Struct_800059D4(x - v.x, y - v.y, z - v.z); }
    Struct_800059D4 operator-() const { return Struct_800059D4(-x, -y, -z); }
    Struct_800059D4 operator*(float s) const { return Struct_800059D4(x * s, y * s, z * s); }
    Struct_800059D4& operator-=(const Struct_800059D4& v) {
        x -= v.x;
        y -= v.y;
        z -= v.z;
        return *this;
    }
    float fn_lengthSq() const { return x * x + y * y + z * z; }
    float& operator[](int i) { return (&x)[i]; }
    const float& operator[](int i) const { return (&x)[i]; }
    /* 0x00 */ float x, y, z;
};

// A 3D vector. Its default constructor is inline but defined after the class: files that use it
// before seeing the definition call the out-of-line copy (0x80007C74).
struct Struct_80007C74 {
    Struct_80007C74();
    Struct_80007C74(float x, float y, float z) : x(x), y(y), z(z) {}
    // 0x80009D5C
    Struct_80007C74(const Struct_80007C74& v) : x(v.x), y(v.y), z(v.z) {}
    Struct_80007C74(const RwV3d& v) : x(v.x), y(v.y), z(v.z) {}
    // 0x80009CCC
    Struct_80007C74& operator=(const Struct_80007C74& v) {
        x = v.x;
        y = v.y;
        z = v.z;
        return *this;
    }
    Struct_80007C74& operator=(const RwV3d& v) {
        x = v.x;
        y = v.y;
        z = v.z;
        return *this;
    }
    // As RenderWare's vector
    operator const RwV3d&() const { return *reinterpret_cast<const RwV3d*>(this); }
    // 0x80009CF4
    float& operator[](int i) { return (&x)[i]; }
    // 0x80009CE8
    const float& operator[](int i) const { return (&x)[i]; }
    // 0x80009D78
    Struct_80007C74 operator-(const Struct_80007C74& v) const {
        return Struct_80007C74(x - v.x, y - v.y, z - v.z);
    }
    Struct_80007C74 operator-() const {
        return Struct_80007C74(-x, -y, -z);
    }
    Struct_80007C74 operator+(const Struct_80007C74& v) const {
        return Struct_80007C74(x + v.x, y + v.y, z + v.z);
    }
    Struct_80007C74 operator*(float s) const {
        return Struct_80007C74(x * s, y * s, z * s);
    }
    Struct_80007C74& operator+=(const Struct_80007C74& v) {
        x += v.x;
        y += v.y;
        z += v.z;
        return *this;
    }
    Struct_80007C74& operator-=(const Struct_80007C74& v) {
        x -= v.x;
        y -= v.y;
        z -= v.z;
        return *this;
    }
    Struct_80007C74& operator*=(float s) {
        x *= s;
        y *= s;
        z *= s;
        return *this;
    }
    float fn_lengthSq() const { return x * x + y * y + z * z; }
    float fn_length() const;
    // How far it is from v
    float fn_distanceTo(const Struct_80007C74& v) const { return (*this - v).fn_length(); }
    // 0x80009D00
    // The axis (0-2) with the largest magnitude
    int fn_80009D00() const {
        float ax = fabsf(x);
        float ay = fabsf(y);
        float az = fabsf(z);
        if (ax > ay) {
            return ax > az ? 0 : 2;
        }
        return ay > az ? 1 : 2;
    }
    /* 0x00 */ float x, y, z;
};

inline float fn_dot(const Struct_800059D4& a, const Struct_800059D4& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline float fn_dot(const Struct_80007C74& a, const Struct_80007C74& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline float fn_dot(const Struct_80007C74& a, const Struct_800059D4& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline float fn_dot(const Struct_800059D4& a, const Struct_80007C74& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline Struct_80007C74 fn_cross(const Struct_80007C74& a, const Struct_80007C74& b) {
    return Struct_80007C74(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

// The length of v
inline float fn_length(const Struct_80007C74& v) {
    return sqrtf(v.fn_lengthSq());
}
inline float Struct_80007C74::fn_length() const {
    return ::fn_length(*this);
}
// Whether v is zero
inline bool fn_isZero(const Struct_80007C74& v) {
    return v.x == 0.0f && v.y == 0.0f && 0.0f == v.z;
}
// Whether each of a's components is within eps of b's
inline bool fn_near(const Struct_80007C74& a, const Struct_80007C74& b, float eps) {
    if (fabsf(a.x - b.x) > eps) {
        return false;
    }
    if (fabsf(a.y - b.y) > eps) {
        return false;
    }
    if (fabsf(a.z - b.z) > eps) {
        return false;
    }
    return true;
}
// How far apart a and b are, squared and not
inline float fn_distanceSq(const Struct_80007C74& a, const Struct_80007C74& b) {
    return (a - b).fn_lengthSq();
}
inline float fn_distance(const Struct_80007C74& a, const Struct_80007C74& b) {
    return sqrtf(fn_distanceSq(a, b));
}

// x kept between lo and hi
inline float fn_clamp(const float& x, const float& lo, const float& hi) {
    return x < lo ? lo : (x > hi ? hi : x);
}
inline int fn_clamp(const int& x, const int& lo, const int& hi) {
    return x < lo ? lo : (x > hi ? hi : x);
}

// The value t of the way from a to b
inline float fn_lerp(float a, float b, float t) {
    return t * (b - a) + a;
}

// A random number from min to max
inline float fn_randRange(float min, float max) {
    float r = rand() / 32767.0f;
    return r * (max - min) + min;
}


// An oriented box: its axes, half extents along them, and center (no code of its own is known)
struct Struct_80007C78 {
    /* 0x00 */ Struct_80007C74 unk0[3];
    /* 0x24 */ Struct_800059D4 unk24;
    /* 0x30 */ Struct_800059D4 unk30;
};

// A link in a doubly linked list (a list's head is a link too, pointing at itself when empty)
struct Struct_80008A8C {
    /* 0x00 */ Struct_80008A8C* unk0;
    /* 0x04 */ Struct_80008A8C* unk4;
};

// An iterator over a list of T (the list's node is one of T's bases; the head is a bare node). The
// original's may be the same template as the k-d tree's iterator (Struct_80009A84, unk_80008514.h).
// A unit starts one with it(&list) or with it.fn_begin(&list): which one is what gives its code.
template <class T>
struct Struct_80049D3C_Iter {
    Struct_80049D3C_Iter() {
        unk0 = 0;
        unk4 = 0;
    }
    Struct_80049D3C_Iter(Struct_80008A8C* head) {
        Struct_80049D3C_Iter* p = this;
        p->unk0 = static_cast<T*>(head->unk0);
        p->unk4 = head;
    }
    // Starts it at the front of a list
    void fn_begin(Struct_80008A8C* head) {
        Struct_80049D3C_Iter* p = this;
        p->unk0 = static_cast<T*>(head->unk0);
        p->unk4 = head;
    }
    // Starts it at the back of a list
    void fn_rbegin(Struct_80008A8C* head) {
        Struct_80049D3C_Iter* p = this;
        p->unk0 = static_cast<T*>(head->unk4);
        p->unk4 = head;
    }
    // Whether it isn't at the end
    bool fn_valid() { return unk4 != 0 && static_cast<Struct_80008A8C*>(unk0) != unk4; }
    void operator++() { unk0 = static_cast<T*>(unk0->Struct_80008A8C::unk0); }
    void operator--() { unk0 = static_cast<T*>(unk0->Struct_80008A8C::unk4); }
    // it++ (the link is read as const: a loop that takes the link off needs that)
    void operator++(int) {
        const Struct_80008A8C* link = unk0;
        unk0 = static_cast<T*>(link->unk0);
    }
    T* operator*() { return unk0; }

    /* 0x00 */ T* unk0;
    /* 0x04 */ Struct_80008A8C* unk4;
};

#endif
