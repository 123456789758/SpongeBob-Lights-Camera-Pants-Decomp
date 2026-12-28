#ifndef ENGINE_MATRIXUTIL_H
#define ENGINE_MATRIXUTIL_H

// The file name is made up (the original's isn't known).
// A hash table and the transform helpers of MatrixUtil.cpp. The names are made up; unknown things
// keep their address names.

#include "engine/physics/Transform.h"

struct RwMatrixTag;
struct RtQuat;
struct Matrix;

// HashTableEntry::m_flags
enum {
    HASH_ENTRY_USED = 1
};

// An entry of the hash table below
struct HashTableEntry {
    /* 0x00 */ void* m_key;
    /* 0x04 */ void* m_value;
    /* 0x08 */ unsigned int m_flags;  // HASH_ENTRY_
    /* 0x0C */ HashTableEntry* m_next;
};

// A hash table that keeps its chains in its own entries (a power of two of them)
class HashTable {
public:
    // a_compare gives 0 for equal keys
    HashTable(unsigned int a_minCount, unsigned int (*a_hash)(const void* a_key),
              int (*a_compare)(const void* a_left, const void* a_right));
    ~HashTable();
    // Empties the table
    void Clear();
    // Adds a_value under a_key and returns NULL. If the key is already in: returns the old value,
    // replaced, if a_replace is set, else a_value (nothing changes).
    void* Insert(void* a_key, void* a_value, bool a_replace);
    // The value under a_key (NULL if none)
    void* Find(const void* a_key);
    // Doubles the number of entries (a_grow), else halves it (never down to the fewest); false if
    // it didn't change
    bool Resize(int a_grow);

    /* 0x00 */ HashTableEntry* m_entries;
    /* 0x04 */ HashTableEntry* m_freeEntry;  // the next free one, going down from the end
    /* 0x08 */ unsigned int m_minCount;
    /* 0x0C */ unsigned int m_capacity;
    /* 0x10 */ unsigned int m_count;
    /* 0x14 */ unsigned int (*m_hash)(const void* a_key);
    /* 0x18 */ int (*m_compare)(const void* a_left, const void* a_right);
};

// Look from a_eye at a_target (in two axis conventions)
void MatrixLookAt(RwMatrixTag* a_matrix, const Vector3* a_eye, const Vector3* a_target,
                  const Vector3* a_up);
void TransformLookAt(Transform* a_matrix, const Vector3* a_eye, const Vector3* a_target,
                     const Vector3* a_up);
// Looks at a_target, with the matrix's up and at axes first turned to the picked axes
void MatrixLookAtAxes(RwMatrixTag* a_matrix, const Vector3* a_eye, const Vector3* a_target,
                      const Vector3* a_up, int a_upAxis, int a_atAxis);
// Turns by a quaternion, after or before what the matrix does
void MatrixRotate(RwMatrixTag* a_matrix, const RtQuat* a_rotation);
void MatrixPreRotate(RwMatrixTag* a_matrix, const RtQuat* a_rotation);
// Invert in place: a transform with no scale, or any transform
void TransformInvertRigid(Transform* a_matrix);
void MatrixInvert(RwMatrixTag* a_matrix);
// a_out = a_first's inverse, then a_second
void TransformInvertMultiply(Transform* a_out, const Transform* a_first, const Transform* a_second);
// Takes the scale out of the axes (into a_scale, unless it's NULL)
void TransformRemoveScale(Transform* a_matrix, Vector3* a_scale);
// The scale of each axis
void MatrixGetScale(const RwMatrixTag* a_matrix, Vector3* a_scale);
// a_matrix = a_matrix then a_other; a_matrix = a_other then a_matrix
void MatrixAppend(RwMatrixTag* a_matrix, const RwMatrixTag* a_other);
void MatrixPrepend(RwMatrixTag* a_matrix, const RwMatrixTag* a_other);
// a_out = a_second then a_first
void TransformMultiply(Transform* a_out, const Transform* a_first, const Transform* a_second);

// The identity transform and a zero one
extern Matrix g_identityMatrix;
extern Matrix g_zeroMatrix;

#endif
