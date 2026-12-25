#ifndef ENGINE_UNK_TYPES_H
#define ENGINE_UNK_TYPES_H

#include <math.h>
#include <cstdlib>
#include <cstring>
#include <new>

// Engine types used by more than one file, under placeholder names until their real ones turn up.

// RenderWare's vector
struct RwV3d {
    float x;
    float y;
    float z;
};

// RenderWare's bounding sphere
struct RwSphere {
    RwV3d center;
    float radius;
};

// A 3D vector (only inline code is known; named after the first function using it)
struct Struct_800059D4 {
    Struct_800059D4() {}
    Struct_800059D4(float x, float y, float z) : x(x), y(y), z(z) {}
    Struct_800059D4 operator+(const Struct_800059D4& v) const { return Struct_800059D4(x + v.x, y + v.y, z + v.z); }
    Struct_800059D4 operator-(const Struct_800059D4& v) const { return Struct_800059D4(x - v.x, y - v.y, z - v.z); }
    Struct_800059D4 operator-() const { return Struct_800059D4(-x, -y, -z); }
    Struct_800059D4 operator*(float s) const { return Struct_800059D4(x * s, y * s, z * s); }
    float fn_lengthSq() const { return x * x + y * y + z * z; }
    float& operator[](int i) { return (&x)[i]; }
    const float& operator[](int i) const { return (&x)[i]; }
    float x, y, z;
};

// A 3D vector. Its default constructor is inline but defined after the class: files that use it
// before seeing the definition call the out-of-line copy (0x80007C74).
struct Struct_80007C74 {
    Struct_80007C74();
    Struct_80007C74(float x, float y, float z) : x(x), y(y), z(z) {}
    Struct_80007C74(const Struct_80007C74& v) : x(v.x), y(v.y), z(v.z) {}
    Struct_80007C74(const RwV3d& v) : x(v.x), y(v.y), z(v.z) {}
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
    float& operator[](int i) { return (&x)[i]; }
    const float& operator[](int i) const { return (&x)[i]; }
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
    float x, y, z;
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

// A growable array. Named after its first copies of code (unk_80008514.cpp); unk_8000C478.cpp has
// the copies for several other element types. It holds raw memory: entries are copied in and out
// with memcpy and never constructed or destroyed.
template <class T>
struct Struct_80009A94 {
    // The capacity a first grow starts from
    static unsigned int lbl_804E5400;

    Struct_80009A94() {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
    }
    // A copy of a's entries (its grow step isn't copied)
    Struct_80009A94(const Struct_80009A94& a) {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
        fn_resize(a.unk4);
        memcpy(unk0, a.unk0, unk4 * sizeof(T));
    }
    ~Struct_80009A94() {
        if (unk0 != 0) {
            operator delete[](unk0);
        }
    }

    T& operator[](unsigned int i) { return unk0[i]; }
    const T& operator[](unsigned int i) const { return unk0[i]; }

    void fn_80009A94(const T& v) {
        if (unk4 >= unk8) {
            fn_80009B00(unk4 + 1, false);
        }
        unk0[unk4++] = v;
    }
    // The index of the last v (-1 if none)
    unsigned int fn_find(const T& v) const {
        if (unk4 == 0) {
            return -1;
        }
        unsigned int i = unk4 - 1;
        do {
            if (unk0[i] == v) {
                return i;
            }
        } while (i-- != 0);
        return -1;
    }
    // Takes out the i'th entry (the last one takes its place)
    void fn_erase(unsigned int i) {
        if (--unk4 != i) {
            unk0[i] = unk0[unk4];
        }
    }
    // Takes out the last v (if there is one)
    void fn_remove(const T& v) {
        unsigned int i = fn_find(v);
        if (i == -1) {
            return;
        }
        if (i < unk4) {
            fn_erase(i);
        }
    }
    // Frees the entries
    void fn_clear() {
        if (unk0 != 0) {
            operator delete[](unk0);
            unk0 = 0;
        }
        unk8 = 0;
        unk4 = 0;
    }
    // Takes out the i'th entry (if there is one)
    void fn_removeAt(unsigned int i) {
        if (i < unk4) {
            fn_erase(i);
        }
    }
    // Takes out the i'th entry, keeping the rest in order (if there is one)
    void fn_eraseOrdered(unsigned int i) {
        if (i < unk4) {
            memmove(&unk0[i], &unk0[i + 1], (unk4 - (i + 1)) * sizeof(T));
            unk4--;
        }
    }
    void fn_resize(unsigned int n) {
        if (n > unk8) {
            fn_80009B00(n, false);
        }
        unk4 = n;
    }
    // Adds an entry at the end (for the caller to fill in)
    T& fn_add() {
        if (unk4 >= unk8) {
            fn_80009B00(unk4 + 1, false);
        }
        return unk0[unk4++];
    }
    // Puts v in at i (at the end if i is past it)
    void fn_insert(unsigned int i, const T& v) {
        if (i >= unk4) {
            fn_80009A94(v);
            return;
        }
        if (unk4 >= unk8) {
            fn_80009B00(unk4 + 1, false);
        }
        memmove(&unk0[i + 1], &unk0[i], (unk4 - i) * sizeof(T));
        unk0[i] = v;
        unk4++;
    }

    // Grows the capacity to at least n (by unkC at a time, else to a power of two)
    void fn_80009B00(unsigned int n, bool);

    T* unk0;
    unsigned int unk4;
    unsigned int unk8;
    unsigned int unkC;
};

template <class T>
unsigned int Struct_80009A94<T>::lbl_804E5400 = 4;

template <class T>
void Struct_80009A94<T>::fn_80009B00(unsigned int n, bool) {
    if (unk8 < n) {
        unsigned int cap;
        if (unkC != 0) {
            cap = unkC * (n / unkC + 1);
        } else {
            unsigned int v = n + 1;
            if (lbl_804E5400 > v) {
                v = lbl_804E5400;
            }
            v--;
            v |= v >> 16;
            v |= v >> 8;
            v |= v >> 4;
            v |= v >> 2;
            v |= v >> 1;
            cap = v + 1;
        }
        T* p = (T*)operator new[](cap * sizeof(T));
        if (unk0 != 0) {
            memcpy(p, unk0, unk4 * sizeof(T));
            operator delete[](unk0);
        }
        unk0 = p;
        unk8 = cap;
    }
}

// An oriented box: its axes, half extents along them, and center (no code of its own is known)
struct Struct_80007C78 {
    Struct_80007C74 unk0[3];
    Struct_800059D4 unk24;
    Struct_800059D4 unk30;
};

// A link in a doubly linked list (a list's head is a link too, pointing at itself when empty)
struct Struct_80008A8C {
    Struct_80008A8C* unk0;
    Struct_80008A8C* unk4;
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
    // Whether it isn't at the end
    bool fn_valid() { return unk4 != 0 && static_cast<Struct_80008A8C*>(unk0) != unk4; }
    void operator++() { unk0 = static_cast<T*>(unk0->Struct_80008A8C::unk0); }
    T* operator*() { return unk0; }

    T* unk0;
    Struct_80008A8C* unk4;
};

#endif
