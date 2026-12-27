#ifndef ENGINE_UNK_8000DCDC_H
#define ENGINE_UNK_8000DCDC_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80026CAC.h"

// The plane, and finding the best object of a list. That the two share a header shows in the
// order of the code in the files that use both. Placeholder names throughout.

// A plane: the normal and distance
struct Struct_8000DCDC {
    // 0x8006167C
    Struct_8000DCDC() {}
    // 0x800111A8
    ~Struct_8000DCDC() {}
    // The plane through p with normal n
    Struct_8000DCDC(const Struct_80007C74& n, const Struct_80007C74& p) {
        unkC = fn_dot(n, p);
        unk0 = n;
    }
    // Sets the plane to the one through p with normal n
    void fn_set(const Struct_80007C74& n, const Struct_80007C74& p) {
        unk0 = n;
        unkC = fn_dot(n, p);
    }
    // How far p is in front of the plane
    float fn_distance(const Struct_80007C74& p) const { return fn_dot(unk0, p) - unkC; }
    // Which sides of the plane the points p (count of them) are, more than eps away: 0 on it, 1 in
    // front, 2 behind, 3 both (unk_8009674C.cpp)
    int fn_800967E0(const Struct_80007C74* p, int count, float eps) const;
    // Clips the polygon in (count vertices) by the plane into out; how many vertices are left
    // (unk_8009674C.cpp)
    int fn_8009687C(const Struct_80007C74* in, int count, Struct_80007C74* out) const;

    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ float unkC;
};

// Whether a is the smaller (unk_801AB774.cpp)
bool fn_801B2214(const float* a, const float* b);
// How far the object h is for is from pos (unk_8019B028.cpp)
float fn_8019B4F0(const Struct_80026CAC* h, const Struct_80007C74* pos);

template <class T, class K, class C>
Struct_80026CAC fn_80238028(const Struct_80009A94<T>& list, K key,
                            float (*score)(const Struct_80026CAC*, K),
                            bool (*better)(const float*, const float*),
                            bool (*filter)(const Struct_80026CAC*, C), C context,
                            float* bestScore);

// 0x80237FDC, 0x80242418
// The object nearest to pos, of those the filter lets through
template <class T, class C>
Struct_80026CAC fn_80237FDC(const Struct_80009A94<T>& list, const Struct_80007C74* pos,
                            bool (*filter)(const Struct_80026CAC*, C), C context) {
    return fn_80238028(list, pos, fn_8019B4F0, fn_801B2214, filter, context, 0);
}

// 0x80234A1C, 0x80234B24, 0x80238028, 0x80242464
// The object whose score for key is the best (as better says), of those the filter lets through.
// Its score goes to bestScore
template <class T, class K, class C>
Struct_80026CAC fn_80238028(const Struct_80009A94<T>& list, K key,
                            float (*score)(const Struct_80026CAC*, K),
                            bool (*better)(const float*, const float*),
                            bool (*filter)(const Struct_80026CAC*, C), C context,
                            float* bestScore) {
    Struct_80026CAC best;
    float bestSoFar;
    for (unsigned int i = 0; i < list.unk4; i++) {
        Struct_80026CAC h = list[i];
        if (filter == 0 || filter(&h, context)) {
            float s = score(&h, key);
            if (best.unk0 == 0 || better(&s, &bestSoFar)) {
                best = h;
                bestSoFar = s;
            }
        }
    }
    if (best.unk0 != 0 && bestScore != 0) {
        *bestScore = bestSoFar;
    }
    return best;
}

#endif
