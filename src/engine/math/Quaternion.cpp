// The file name is made up (the original's isn't known).
// Quaternions (RenderWare's RtQuat): from a rotation matrix, the rotation taking one direction to
// another, from an angle about an axis, to Euler angles, and between two quaternions (slerp), and
// the identity and zero quaternions. RtQuat is RenderWare's name; the other names are made up.
#include "engine/math/Quaternion.h"
#include "engine/objects/GameObject.h"
#include <math.h>

// An RtQuat with a constructor
struct Quat : public RtQuat {
    Quat(float a_x, float a_y, float a_z, float a_w) {
        imag.x = a_x;
        imag.y = a_y;
        imag.z = a_z;
        real = a_w;
    }
};

extern "C" {
// The matrix of a unit quaternion
void MatrixFromQuat(RwMatrixTag* a_matrix, const RtQuat* a_quat);

// 0x80096AA4
void QuatStartup() {}

// 0x80096AA8
void QuatShutdown() {}
}

// Makes it unit length (the identity if it's zero)
static inline void NormalizeQuat(RtQuat* a_quat) {
    float length =
        sqrtf(a_quat->imag.x * a_quat->imag.x + a_quat->imag.y * a_quat->imag.y +
              a_quat->imag.z * a_quat->imag.z + a_quat->real * a_quat->real);
    if (length == 0.0f) {
        a_quat->imag.z = 0.0f;
        a_quat->imag.y = 0.0f;
        a_quat->imag.x = 0.0f;
        a_quat->real = 1.0f;
    } else {
        float scale = 1.0f / length;
        a_quat->imag.x *= scale;
        a_quat->imag.y *= scale;
        a_quat->imag.z *= scale;
        a_quat->real *= scale;
    }
}

// A matrix element by row and column (each row has a fourth word)
static inline float Element(const float* a_elements, int a_row, int a_column) {
    return a_elements[a_row * 4 + a_column];
}

// The axis after each (x, y, z)
static int s_nextAxis[] = {1, 2, 0};

extern "C" {

// 0x80096AAC
// From the rotation in a matrix
void QuatFromMatrix(RtQuat* a_quat, const RwMatrixTag* a_matrix, bool a_normalize) {
    // The matrix's rows (its words: each row has a fourth)
#if AVOID_UB
    // a matrix isn't an array of floats
    const float elements[12] = {a_matrix->right.x, a_matrix->right.y, a_matrix->right.z, 0.0f,
                                a_matrix->up.x, a_matrix->up.y, a_matrix->up.z, 0.0f,
                                a_matrix->at.x, a_matrix->at.y, a_matrix->at.z, 0.0f};
#else
    const float* elements = &a_matrix->right.x;
#endif
    int axis = 0;
    float trace = elements[0] + elements[5] + elements[10];
    if (trace >= 0.0f) {
        float root = sqrtf(trace + 1.0f);
        float scale = 0.5f / root;
        a_quat->real = 0.5f * root;
        a_quat->imag.x = scale * (elements[6] - elements[9]);
        a_quat->imag.y = scale * (elements[8] - elements[2]);
        a_quat->imag.z = scale * (elements[1] - elements[4]);
    } else {
#if AVOID_UB
        float vector[3];  // x, y and z aren't an array
#else
        float* vector = &a_quat->imag.x;
#endif
        if (elements[5] > elements[0]) {
            axis = 1;
        }
        if (elements[10] > Element(elements, axis, axis)) {
            axis = 2;
        }
        int nextAxis = s_nextAxis[axis];
        int lastAxis = s_nextAxis[nextAxis];
        float root = sqrtf(Element(elements, axis, axis) - Element(elements, nextAxis, nextAxis) -
                           Element(elements, lastAxis, lastAxis) + 1.0f);
        float scale = 0.5f / root;
        vector[axis] = 0.5f * root;
        a_quat->real = scale * (Element(elements, nextAxis, lastAxis) -
                                Element(elements, lastAxis, nextAxis));
        vector[nextAxis] = scale * (Element(elements, axis, nextAxis) +
                                    Element(elements, nextAxis, axis));
        vector[lastAxis] = scale * (Element(elements, axis, lastAxis) +
                                    Element(elements, lastAxis, axis));
#if AVOID_UB
        a_quat->imag.x = vector[0];
        a_quat->imag.y = vector[1];
        a_quat->imag.z = vector[2];
#endif
    }
    if (a_normalize) {
        NormalizeQuat(a_quat);
    }
}

// 0x80096F48
// The rotation taking one direction to another (both unit length)
void QuatFromTo(RtQuat* a_quat, const RwV3d* a_from, const RwV3d* a_to) {
    // The unit vector halfway between them
    RwV3d halfway;
    halfway.x = a_from->x;
    halfway.y = a_from->y;
    halfway.z = a_from->z;
    halfway.x += a_to->x;
    halfway.y += a_to->y;
    halfway.z += a_to->z;
    float length = sqrtf(halfway.x * halfway.x + halfway.y * halfway.y + halfway.z * halfway.z);
#if FIX_BUGS
    // Opposite (but for rounding): a half turn about an axis at right angles to them, the nearest one
    // to upright unless they are nearly upright themselves
    const float oppositeLength = 1e-5f;
    const float uprightY = 0.99f;
    if (length < oppositeLength) {
        bool isUpright = fabsf(a_from->y) > uprightY;
        RwV3d axis;
        axis.x = isUpright ? 1.0f : 0.0f;
        axis.y = isUpright ? 0.0f : 1.0f;
        axis.z = 0.0f;
        float along = isUpright ? a_from->x : a_from->y;  // the axis's part along a_from
        axis.x -= along * a_from->x;
        axis.y -= along * a_from->y;
        axis.z -= along * a_from->z;
        float axisScale = 1.0f / sqrtf(axis.x * axis.x + axis.y * axis.y + axis.z * axis.z);
        a_quat->imag.x = axis.x * axisScale;
        a_quat->imag.y = axis.y * axisScale;
        a_quat->imag.z = axis.z * axisScale;
        a_quat->real = 0.0f;
        return;
    }
#endif
    //! @bug: opposite directions give a zero halfway vector, so the zero quaternion comes out instead
    //! of a half turn (a flyer whose target is exactly behind it doesn't turn that frame)
    if (length == 0.0f) {
        halfway.x = halfway.y = halfway.z = 0.0f;
    } else {
        float scale = 1.0f / length;
        halfway.x *= scale;
        halfway.y *= scale;
        halfway.z *= scale;
    }
    a_quat->imag.x = a_from->y * halfway.z - a_from->z * halfway.y;
    a_quat->imag.y = a_from->z * halfway.x - a_from->x * halfway.z;
    a_quat->imag.z = a_from->x * halfway.y - a_from->y * halfway.x;
    a_quat->real = a_from->x * halfway.x + a_from->y * halfway.y + a_from->z * halfway.z;
}

// 0x800970CC
// The rotation by an angle (radians) about an axis
void QuatFromAxisAngle(RtQuat* a_quat, const RwV3d* a_axis, float a_angle, bool a_normalize) {
    float sine;
    float halfAngle = 0.5f * a_angle;
    sine = sin(halfAngle);
    a_quat->real = cos(halfAngle);
    a_quat->imag.x = a_axis->x * sine;
    a_quat->imag.y = a_axis->y * sine;
    a_quat->imag.z = a_axis->z * sine;
    if (a_normalize) {
        NormalizeQuat(a_quat);
    }
}

// The slerp weights of two quaternions, from the cosine of the angle between them (inlined
// everywhere, so the original has no copy of its own)
void SlerpWeights(float a_cosine, float a_fraction, float* a_fromWeight, float* a_toWeight) {
    if (1.0f - a_cosine > 1e-6f) {
        float angle = acos(a_cosine);
        float scale = 1.0f / (float)sin(angle);
        *a_fromWeight = scale * (float)sin((1.0f - a_fraction) * angle);
        *a_toWeight = scale * (float)sin(a_fraction * angle);
    } else {
        *a_fromWeight = 1.0f - a_fraction;
        *a_toWeight = a_fraction;
    }
}

// 0x800972DC
// The quaternion's rotation as angles about x, y and z
void QuatToAngles(const RtQuat* a_quat, RwV3d* a_angles) {
    RwMatrixTag matrix __attribute__((aligned(16)));
    matrix.flags = 0;
    float quatX = a_quat->imag.x;
    float quatY = a_quat->imag.y;
    float quatZ = a_quat->imag.z;
    float quatW = a_quat->real;
    // The length isn't used (all that's left of it is sqrtf's comparison with 0)
    float length = sqrtf(quatX * quatX + quatY * quatY + quatZ * quatZ + quatW * quatW);
    MatrixFromQuat(&matrix, a_quat);
#if AVOID_UB
    // rounding can take a matrix element just past -1 or 1, where asin and acos have no answer
    a_angles->y = asin(Clamp(-matrix.right.z, -1.0f, 1.0f));
#else
    a_angles->y = asin(-matrix.right.z);
#endif
    //! @bug: only +90 degrees about y is special-cased; at -90 both atan2s get (nearly) zeros. No
    //! effect in the game: an object turned only about y comes out as the same rotation, and none
    //! the scripts ask is tilted as well
#if FIX_BUGS
    if (fabsf(fabsf(a_angles->y) - 1.5707964f) < 1e-12)
#else
    if (fabsf(a_angles->y - 1.5707964f) < 1e-12)
#endif
    {
        a_angles->x = 0.0f;
#if FIX_BUGS
        // With no turn about x left, up gives the one about z, sign and all
        a_angles->z = atan2(-matrix.up.x, matrix.up.y);
#else
        a_angles->y = 1.5707964f;
#if AVOID_UB
        a_angles->z = acos(Clamp(matrix.up.y, -1.0f, 1.0f));
#else
        a_angles->z = acos(matrix.up.y);
#endif
#endif
    } else {
        a_angles->x = atan2(matrix.up.z, matrix.at.z);
        a_angles->z = atan2(matrix.right.y, matrix.right.x);
    }
}

// 0x800973CC
// Slerp: a_fraction of the way between them, along the shorter way
void QuatSlerp(RtQuat* a_quat, const RtQuat* a_from, const RtQuat* a_to, float a_fraction) {
    float toW = a_to->real;
    bool same = a_from->real == toW && a_from->imag.x == a_to->imag.x &&
                a_from->imag.y == a_to->imag.y && a_from->imag.z == a_to->imag.z;
    if (same) {
        a_quat->imag.x = a_from->imag.x;
        a_quat->imag.y = a_from->imag.y;
        a_quat->imag.z = a_from->imag.z;
        a_quat->real = a_from->real;
        return;
    }
    float toX, toY, toZ;
    float cosine = a_from->imag.x * (toX = a_to->imag.x) + a_from->imag.y * (toY = a_to->imag.y) +
                   a_from->imag.z * (toZ = a_to->imag.z) + a_from->real * toW;
    if (cosine < 0.0f) {
        cosine = -cosine;
        toX = -toX;
        toY = -toY;
        toZ = -toZ;
        toW = -toW;
    }
    float toWeight;
    float fromWeight;
    SlerpWeights(cosine, a_fraction, &fromWeight, &toWeight);
    a_quat->imag.x = fromWeight * a_from->imag.x + toWeight * toX;
    a_quat->imag.y = fromWeight * a_from->imag.y + toWeight * toY;
    a_quat->imag.z = fromWeight * a_from->imag.z + toWeight * toZ;
    a_quat->real = fromWeight * a_from->real + toWeight * toW;
}
}

// The identity, and zero
Quat g_identityQuat(0.0f, 0.0f, 0.0f, 1.0f);
Quat g_zeroQuat(0.0f, 0.0f, 0.0f, 0.0f);
