#ifndef ENGINE_VECTOR3NORMALIZE_H
#define ENGINE_VECTOR3NORMALIZE_H

// The file name is made up (the original's isn't known).
// Making Vector3s unit length, for the files that share these helpers. The names are made up.

#include "engine/EngineTypes.h"

// Makes it a unit vector (zero stays zero); returns the old length
inline float Normalize(Vector3& a_vector) {
    float length = sqrtf(a_vector.LengthSquared());
    if (length == 0.0f) {
        a_vector.x = a_vector.y = a_vector.z = 0.0f;
    } else {
        a_vector *= 1.0f / length;
    }
    return length;
}

// The same, by pointer
inline void Normalize(Vector3* a_vector) {
    float length = sqrtf(a_vector->LengthSquared());
    if (length == 0.0f) {
        a_vector->x = a_vector->y = a_vector->z = 0.0f;
    } else {
        float scale = 1.0f / length;
        float scaledX = a_vector->x;
        float scaledY = a_vector->y;
        float scaledZ = a_vector->z;
        scaledX *= scale;
        scaledY *= scale;
        scaledZ *= scale;
        a_vector->x = scaledX;
        a_vector->y = scaledY;
        a_vector->z = scaledZ;
    }
}

inline Vector3 Normalized(Vector3 a_vector) {
    Normalize(a_vector);
    return a_vector;
}

// Normalize with Length in place of sqrtf, which some files need to match
inline float SetUnitLength(Vector3& a_vector) {
    float length = Length(a_vector);
    if (length == 0.0f) {
        a_vector.x = a_vector.y = a_vector.z = 0.0f;
    } else {
        a_vector *= 1.0f / length;
    }
    return length;
}

// a_vector at unit length (zero stays zero)
inline void CopyNormalized(Vector3& a_out, const Vector3& a_vector) {
    a_out = a_vector;
    Normalize(a_out);
}

// Makes it a_length long (zero stays zero)
inline void ScaleToLength(Vector3& a_vector, float a_length) {
    Normalize(a_vector);
    a_vector *= a_length;
}

#endif
