// The file name is made up (the original's isn't known).
// Clipping a polygon by a frustum's planes, and testing whether a point is inside a polygon (and
// finding the nearest point on it). The names are made up.
#include "engine/math/unk_80093398.h"

// 0x80093398
int Struct_80093398::fn_80093398(const Struct_80007C74* verts, int count, Struct_80007C74* out,
                                 unsigned int mask) {
    // Clipped from one buffer into the other, a plane at a time
    Struct_80007C74 buf[2][12];
    memcpy(buf[0], verts, count * sizeof(Struct_80007C74));
    int cur = 0;
    unsigned int bit = 1;
    for (int n = 6, i = 0; n != 0; n--, i++, bit <<= 1) {
        if (mask & bit) {
            count = unk4[i].fn_8009687C(buf[cur], count, buf[cur ^ 1]);
            if (count == 0) {
                return 0;
            }
            cur ^= 1;
        }
    }
    memcpy(out, buf[cur], count * sizeof(Struct_80007C74));
    return count;
}

// out = a - b
static inline void fn_setDifference(Struct_800059D4& out, const Struct_800059D4& a,
                                    const Struct_800059D4& b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

// Puts out t of the way along the edge from a by d (d becomes the step)
static inline void fn_onEdge(Struct_800059D4* out, const Struct_800059D4* a, Struct_800059D4& d,
                             float t) {
    d.x *= t;
    d.y *= t;
    d.z *= t;
    out->x = a->x + d.x;
    out->y = a->y + d.y;
    out->z = a->z + d.z;
}

// 0x80093480
bool fn_80093480(const Struct_800059D4* p, const Struct_800059D4* verts, int count,
                 const Struct_800059D4* n, Struct_800059D4* out) {
    // Tested in 2D, in the two axes besides the normal's largest (c)
    int a;
    int b;
    int c;
    float x = fabsf(n->x);
    float y = fabsf(n->y);
    float z = fabsf(n->z);
    if (z < y) {
        if (y < x) {
            a = 1;
            b = 2;
            c = 0;
        } else {
            a = 2;
            b = 0;
            c = 1;
        }
    } else if (z < x) {
        a = 1;
        b = 2;
        c = 0;
    } else {
        a = 0;
        b = 1;
        c = 2;
    }
    // Inside if it's on the inner side of every edge
    float nc = (*n)[c];
    const Struct_800059D4* end = verts + count;
    const Struct_800059D4* prev = end - 1;
    const Struct_800059D4* v;
    bool inside = true;
    for (v = verts; v < end; prev = v, v++) {
        float side = ((*v)[a] - (*prev)[a]) * ((*p)[b] - (*prev)[b]) -
                     ((*v)[b] - (*prev)[b]) * ((*p)[a] - (*prev)[a]);
        if (side * nc > 0.0f) {
            inside = false;
            break;
        }
    }
    if (inside) {
        if (out != 0) {
            *out = *p;
        }
        return true;
    }
    if (out != 0) {
        // The nearest point on the edge it's outside of (prev to v), going on round the polygon
        // while the nearest is past the edge's end
        Struct_800059D4 q;
        Struct_800059D4 d;
        fn_setDifference(q, *p, *prev);
        fn_setDifference(d, *v, *prev);
        float t = fn_dot(q, d) / d.fn_lengthSq();
        if (t < 0.0f) {
            if (v > verts) {
                *out = *prev;
            } else {
                while (prev > verts && t < 0.0f) {
                    v = prev;
                    prev--;
                    fn_setDifference(q, *p, *prev);
                    fn_setDifference(d, *v, *prev);
                    t = fn_dot(q, d) / d.fn_lengthSq();
                }
                if (t < 0.0f) {
                    *out = *prev;
                } else if (t > 1.0f) {
                    *out = *v;
                } else {
                    fn_onEdge(out, prev, d, t);
                }
            }
        } else if (t > 1.0f) {
            while (v < end - 1 && t > 1.0f) {
                prev = v;
                v++;
                fn_setDifference(q, *p, *prev);
                fn_setDifference(d, *v, *prev);
                t = fn_dot(q, d) / d.fn_lengthSq();
            }
            if (t < 0.0f) {
                *out = *prev;
            } else if (t > 1.0f) {
                *out = *v;
            } else {
                fn_onEdge(out, prev, d, t);
            }
        } else {
            fn_onEdge(out, prev, d, t);
        }
    }
    return false;
}
