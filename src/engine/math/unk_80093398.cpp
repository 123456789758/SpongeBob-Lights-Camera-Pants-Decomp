// The file name is made up (the original's isn't known).
// Clipping a polygon by a frustum's planes, and testing whether a point is inside a polygon (and
// finding the nearest point on it). The names are made up.
// NON-MATCHING: 2 of 2 functions still differ (each has a note).
#include "engine/math/unk_80093398.h"

int Struct_80093398::fn_80093398(const Struct_80007C74* verts, int count, Struct_80007C74* out,
                                 unsigned int mask) {
    // NON-MATCHING: the original counts the loop down (subic./bne); ours counts i up to 6.
    // Clipped from one buffer into the other, a plane at a time
    Struct_80007C74 buf[2][12];
    memcpy(buf[0], verts, count * sizeof(Struct_80007C74));
    int cur = 0;
    unsigned int bit = 1;
    for (int i = 0; i < 6; i++, bit <<= 1) {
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

// The point t of the way along the edge from a by d
static inline void fn_onEdge(Struct_800059D4* out, const Struct_800059D4* a,
                             const Struct_800059D4& d, float t) {
    Struct_800059D4 step = d * t;
    out->x = a->x + step.x;
    out->y = a->y + step.y;
    out->z = a->z + step.z;
}

bool fn_80093480(const Struct_800059D4* p, const Struct_800059D4* verts, int count,
                 const Struct_800059D4* n, Struct_800059D4* out) {
    // NON-MATCHING: a few float operations are scheduled in a different order (the y term's
    // multiply, and the edge's x difference).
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
    const Struct_800059D4* end = verts + count;
    const Struct_800059D4* prev = end - 1;
    const Struct_800059D4* v;
    float nc = (*n)[c];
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
        float px = p->x;
        float py = p->y;
        float pz = p->z;
        Struct_800059D4 d = *v - *prev;
        float t = ((px - prev->x) * d.x + (py - prev->y) * d.y + (pz - prev->z) * d.z) /
                  d.fn_lengthSq();
        if (t < 0.0f) {
            if (v > verts) {
                *out = *prev;
            } else {
                while (prev > verts && t < 0.0f) {
                    v = prev;
                    prev--;
                    d = *v - *prev;
                    t = ((px - prev->x) * d.x + (py - prev->y) * d.y + (pz - prev->z) * d.z) /
                        d.fn_lengthSq();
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
                d = *v - *prev;
                t = ((px - prev->x) * d.x + (py - prev->y) * d.y + (pz - prev->z) * d.z) /
                    d.fn_lengthSq();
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
