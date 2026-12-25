#ifndef ENGINE_UNK_800122D4_H
#define ENGINE_UNK_800122D4_H

#include "engine/unk_types.h"

// Sphere tests (unk_800122D4.cpp): a sphere against a point, a segment, a polygon and another
// sphere, still or moving. The names are made up.

// Whether a sphere (center, radius) touches a sphere around point (radius r)
bool fn_800122D4(const Struct_800059D4* center, float radius, float* point, float r);
// Where two moving spheres first touch: a (radius ra) moving from a0 to a1 and b (radius rb)
// moving from b0 to b1. Gives the time t (0-1) and the point where they touch.
bool fn_8001231C(const Struct_800059D4* a0, const Struct_800059D4* a1, const Struct_800059D4* b0,
                 const Struct_800059D4* b1, float* t, Struct_800059D4* point, float ra, float rb);
// Whether two moving spheres touch: a (radius ra) moving from a0 to a1 and b (radius rb) moving
// from b0 to b1
bool fn_800126A8(const Struct_800059D4* a0, const Struct_800059D4* a1, const Struct_800059D4* b0,
                 const Struct_800059D4* b1, float ra, float rb);
// Whether a sphere (center, radius) touches a polygon (its normal and vertices)
bool fn_800127BC(const Struct_80007C74* center, const Struct_80007C74* normal,
                 const Struct_80007C74* verts, int count, float radius);
// Where a sphere (radius) moving from start to end first touches a polygon (its normal and
// vertices): t (0-1) and the normal there
bool fn_800128F4(const Struct_800059D4* start, const Struct_800059D4* end,
                 const Struct_800059D4* normal, const Struct_800059D4* verts, int count, float* t,
                 Struct_800059D4* hit, float radius);
// How far along a ray (origin, unit direction dir) it first meets a sphere (center, radius): t
bool fn_800131B0(float radius, const Struct_800059D4* center, const Struct_800059D4* origin,
                 const Struct_800059D4* dir, float* t);
// Where a segment from p0 to p1 first enters a sphere (center, radius): t (0-1) and the point
bool fn_800133E4(const Struct_800059D4* center, const Struct_800059D4* p0,
                 const Struct_800059D4* p1, float* t, Struct_800059D4* point, float radius);
// Whether a sphere (center, radius) touches the segment from p0 to p1
bool fn_800136A4(const Struct_800059D4* center, float radius, const Struct_800059D4* p0,
                 const Struct_800059D4* p1);
// Where a sphere (radius) moving from start to end first touches the segment from a to b: t (0-1)
// and the point of the segment it touches (contact may be 0)
bool fn_80013784(float radius, const Struct_800059D4* start, const Struct_800059D4* end,
                 const Struct_800059D4* a, const Struct_800059D4* b, float* t,
                 Struct_800059D4* contact);

#endif
