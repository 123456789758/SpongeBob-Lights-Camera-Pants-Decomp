#ifndef ENGINE_QUATERNION_H
#define ENGINE_QUATERNION_H

// The file name is made up (the original's isn't known).
// Quaternion functions. RtQuat is RenderWare's own name; the other names are made up.

#include "engine/EngineTypes.h"

struct RwMatrixTag;

// RenderWare's quaternion: its vector part and its scalar part
struct RtQuat {
    /* 0x00 */ RwV3d imag;
    /* 0x0C */ float real;
};

// Quaternion.cpp. a_normalize: make the result unit length.
extern "C" {
// From the rotation in a matrix
void QuatFromMatrix(RtQuat* a_quat, const RwMatrixTag* a_matrix, bool a_normalize);
// The rotation taking one direction to another
void QuatFromTo(RtQuat* a_quat, const RwV3d* a_from, const RwV3d* a_to);
// The rotation by an angle (radians) about an axis
void QuatFromAxisAngle(RtQuat* a_quat, const RwV3d* a_axis, float a_angle, bool a_normalize);
// As angles about x, y and z
void QuatToAngles(const RtQuat* a_quat, RwV3d* a_angles);
// Slerp: a_fraction of the way between them
void QuatSlerp(RtQuat* a_quat, const RtQuat* a_from, const RtQuat* a_to, float a_fraction);
}

#endif
